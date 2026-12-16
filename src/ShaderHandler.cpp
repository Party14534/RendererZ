#include "ShaderHandler.h"
#include "Shaders/Shaders.h"

// Mirrors PointLightBlock's std140 layout in lightPassFragPBR.frag.
struct GPUPointLight {
    float pos[4];
    float attenuation[4];
    float color[4];
};

static void writeVec3(float loc[4], Vec3 vec) {
    loc[0] = vec.x;
    loc[1] = vec.y;
    loc[2] = vec.z;
    loc[3] = 0.f;
}

ShaderHandler::ShaderHandler(Window& _win) : 
    win(_win),
    drawScreen(Drawable::Plane()),
    dLight(Vec3(0., -1., 0.))
{
    u32 width = _win.width;
    u32 height = _win.height;

    gBuffer.init(api->width, api->height);
    saoBuffer.init(RG16, api->width, api->height, RG, FLOAT, NEAREST, NEAREST);
    saoBlurHBuffer.init(RG16, api->width, api->height, RG, FLOAT, NEAREST, NEAREST);

    int dBufferWidth = int(1024.f * (float(width) / float(height)));

    dLightShadowBuffer.init(DEPTH, dBufferWidth, 1024, DEPTH, FLOAT, LINEAR, LINEAR);

    gBufferShader = std::make_shared<ShaderProgram>(
            ShaderProgram::fromStrings(gBufferVertex, gBufferFrag));
    dLightShader = std::make_shared<ShaderProgram>(
            ShaderProgram::fromStrings(dLightVertex, dLightFrag));
    lightPassShader = std::make_shared<ShaderProgram>(
            ShaderProgram::fromStrings(lightPassVertex, lightPassFrag));
    saoPassShader = std::make_shared<ShaderProgram>(
            ShaderProgram::fromStrings(lightPassVertex, saoPassFrag));
    saoBlurPassShader = std::make_shared<ShaderProgram>(
            ShaderProgram::fromStrings(lightPassVertex, saoBlurPassFrag));

    pointLightUBO.init(MAX_POINT_LIGHTS * sizeof(GPUPointLight), 0, DYNAMIC, 0);
    lightPassShader->bindUniformBlock(SHADER_POINT_LIGHT_BLOCK, pointLightUBO);

    // Initialize Lights
    pLights = std::vector<shared<PointLight>>(0);

    drawScreen.setScale(Vec3(2., 2., 0.));
}


/*
 * Uniforms
 */
void ShaderHandler::setGBufferUniforms() {
    gBufferVP = win.cam.GetProjectionMatrix() * win.cam.GetViewMatrix();
}

void ShaderHandler::setDLightUniforms() {
    calcDLightVP();
    
    dLightShader->setMat4(SHADER_LIGHT_SPACE_MATRIX_UNIFORM, dLightVP);
}

void ShaderHandler::setLightPassUniforms() {
    lightPassShader->use();

    // Assign each G-buffer sampler its own texture unit, matching the units
    // bound in GBuffer::bindTextures().
    lightPassShader->bindTexture(SHADER_GPOSITION_UNIFORM, gBuffer.pos);
    lightPassShader->bindTexture(SHADER_GNORMAL_UNIFORM, gBuffer.norm);
    lightPassShader->bindTexture(SHADER_GALBEDO_SPEC_UNIFORM, gBuffer.albedo);
    lightPassShader->bindTexture(SHADER_GMETALLIC_ROUGHNESS_UNIFORM, gBuffer.metallicRoughness);
    lightPassShader->bindTexture(SHADER_GSAO_BLUR_UNIFORM, saoBuffer.tex);
    lightPassShader->bindTexture(SHADER_DIR_SHADOW_MAP_UNIFORM, dLightShadowBuffer.tex);

    setPointLightUniforms();

    lightPassShader->setDirLight(dLight.getDir(), dLight.getColor());

    lightPassShader->setInt(SHADER_POINT_LIGHT_COUNT, pLights.size());

    lightPassShader->setVec3(SHADER_VIEW_POSITION_UNIFORM, win.cam.GetPos());

    lightPassShader->setMat4(SHADER_VIEW_SET_UNIFORM, win.cam.GetViewMatrix());
    lightPassShader->setMat4(SHADER_PROJECTION_SET_UNIFORM, win.cam.GetProjectionMatrix());

    lightPassShader->setMat4(SHADER_LIGHT_SPACE_MATRIX_UNIFORM, dLightVP);

    lightPassShader->setBool(SHADER_SHOW_SAO_UNIFORM, showSao);
}

void ShaderHandler::setSAOPassUniforms() {
    saoPassShader->use();

    saoPassShader->bindTexture(SHADER_GPOSITION_UNIFORM, gBuffer.pos);
    saoPassShader->bindTexture(SHADER_GNORMAL_UNIFORM, gBuffer.norm);

    saoPassShader->setVec3(SHADER_VIEW_POSITION_UNIFORM, win.cam.GetPos());

    saoPassShader->setVec2(SHADER_RESOLUTION_UNIFORM, Vec2(win.width, win.height));

    saoPassShader->setMat4(SHADER_VIEW_SET_UNIFORM, win.cam.GetViewMatrix());
    saoPassShader->setMat4(SHADER_PROJECTION_SET_UNIFORM, win.cam.GetProjectionMatrix());

    saoPassShader->setBool(SHADER_USE_SAO_UNIFORM, useSao);
}

void ShaderHandler::setSAOBlurPassUniforms(Vec2 direction, const Texture& texture) {
    saoBlurPassShader->use();
    saoBlurPassShader->bindTexture(SHADER_GSAO_UNIFORM, texture);
    saoBlurPassShader->setVec2(SHADER_SAO_BLUR_DIRECTION_UNIFORM, direction);
    saoBlurPassShader->setVec2(SHADER_RESOLUTION_UNIFORM, Vec2(win.width, win.height));
}

void ShaderHandler::setPointLightUniforms() {
    u32 count = pLights.size() < MAX_POINT_LIGHTS ? pLights.size() : MAX_POINT_LIGHTS;

    std::vector<GPUPointLight> data(count);
    for (u32 i = 0; i < count; i++) {
        const shared<PointLight>& l = pLights[i];
        writeVec3(data[i].pos, l->getPos());
        writeVec3(data[i].attenuation, l->properties.attenuation);
        writeVec3(data[i].color, Vec3(l->getColor().toRGB()) * l->properties.intensity);
    }

    pointLightUBO.bind();
    glBufferSubData(GL_UNIFORM_BUFFER, 0, count * sizeof(GPUPointLight), data.data());
}

void ShaderHandler::calcDLightVP() {
    double near = 0.1;
    double extent = 32.;
    double shadowDistance = 10000.;
    double far = shadowDistance + extent;

    Vec3 lightDir = dLight.getDir().normalize();
    Vec3 up(0., 1., 0.);

    // Basis matching lookAt()'s internal axes, so the snap below happens
    // in the same space as the shadow map's texel grid.
    Vec3 direction = lightDir * -1.f;
    Vec3 right = up.cross(direction).normalize();
    Vec3 camUp = direction.cross(right);

    // Snap the shadow camera's position to whole shadow-map texels so it
    // moves in fixed-size steps instead of drifting continuously as the
    // camera moves; otherwise each texel covers a different world-space
    // patch every frame and shadow edges shimmer.
    double texelSizeX = (extent * 2.) / double(dLightShadowBuffer.width);
    double texelSizeY = (extent * 2.) / double(dLightShadowBuffer.height);

    Vec3 camPos = win.cam.GetPos();
    //camPos = Vec3(0., 0., 0.);
    float u = camPos.dot(right);
    float w = camPos.dot(camUp);
    float depth = camPos.dot(direction);

    u = float(std::floor(u / texelSizeX) * texelSizeX);
    w = float(std::floor(w / texelSizeY) * texelSizeY);

    Vec3 target = right * u + camUp * w + direction * depth;
    Vec3 eye = target - lightDir * shadowDistance;

    Mat4D p = win.cam.CreateOrthographicMatrix(near, far, extent, -extent, extent, -extent);
    Mat4D v = lookAt(eye, target, up);

    dLightVP = p * v;
}

/*
 * Lighting
 */
void ShaderHandler::addPointLight(PointLight p) {
    pLights.emplace_back(std::make_shared<PointLight>(p));
}

void ShaderHandler::removePointLight(u32 i) {
    pLights.erase(pLights.begin() + i);
}


