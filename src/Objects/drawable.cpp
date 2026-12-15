#include "Drawable.h"
#include "Objects/InstanceData.h"
#include "Shaders/Material.h"
#include "Shaders/Shaders.h"
#include "System/Buffer/Buffer.h"
#include "types.h"

/*
 * Complex Drawable
 */

ComplexDrawable::ComplexDrawable(std::vector<Drawable>& targets) : targets(targets) { }

ComplexDrawable::~ComplexDrawable() { }

void ComplexDrawable::draw(shared<ShaderProgram> defaultShader, const Mat4D& vp) {
    for(auto& target : targets) {
        target.draw(defaultShader, vp);
    }
}

/*
 * Drawable
 */
Drawable::Drawable(shared<Mesh> m) : 
    mesh(m), material(CreateDefaultMaterial()) { }

Drawable::Drawable(shared<Mesh> m, shared<Material> mat) : 
    mesh(m), material(mat) { }

void Drawable::setColor(Color c) { material->color = c; }
Color Drawable::getColor() const { return material->color; }

void Drawable::setPos(Vec3 v) { transform.pos = v; }
Vec3 Drawable::getPos() const { return transform.pos; }

void Drawable::setScale(Vec3 s) { transform.scale = s; }
Vec3 Drawable::getScale() const { return transform.scale; }

void Drawable::setMaterial(shared<Material> m) { material = m; }
shared<Material> Drawable::getMaterial() const { return material; }

void Drawable::rotateX(float angle) { 
    transform.rotation.x = angle;
}

void Drawable::rotateY(float angle) { 
    transform.rotation.y = angle;
}

void Drawable::rotateZ(float angle) { 
    transform.rotation.z = angle;
}

void Drawable::setUVScale(Vec2 scale) { uvScale = scale; }
Vec2 Drawable::getUVScale() const { return uvScale; }

void Drawable::draw(shared<ShaderProgram> shader, const Mat4D& vp) {
    Mat4 model = transform.GetModelMat().transpose();
    if (instanceBuffer == nullptr) {
        instanceBuffer = std::make_shared<ArrayBuffer>();
        instanceBuffer->init(sizeof(InstanceData), 
                model.values, DYNAMIC, 0);
    } else {
        instanceBuffer->updateData(0, sizeof(InstanceData), model.values);
    }

    shader->setMat4(SHADER_VP_SET_UNIFORM, vp);

    if (material != nullptr) {
        shader->setVec3(SHADER_COLOR_UNIFORM, material->color.toRGB());
        material->setMaterial(shader);
    }     

    shader->setVec2(SHADER_UV_SCALE_UNIFORM, uvScale);

    mesh->drawInstanced(*instanceBuffer, 1);
}

void Drawable::drawLightPass(shared<ShaderProgram> shader) {
    Mat4 model = transform.GetModelMat().transpose();
    if (instanceBuffer == nullptr) {
        instanceBuffer = std::make_shared<ArrayBuffer>();
        instanceBuffer->init(sizeof(InstanceData), 
                model.values, STATIC, 0);
    }
    mesh->drawInstanced(*instanceBuffer, 1);
}

/*
 * Instanced Drawable
 */
InstancedDrawable::InstancedDrawable(shared<Mesh> _mesh, shared<Material> _material,
        u32 _count) : 
    mesh(_mesh),
    material(_material),
    count(_count),
    transforms(_count),
    gpuData(_count)
{ }

Transform& InstancedDrawable::operator[](size_t i) {
    dirty = true;
    return transforms[i];
}

size_t InstancedDrawable::size() const { return count; }

void InstancedDrawable::init() {
    instanceBuffer.init(count * sizeof(InstanceData), gpuData.data(), DYNAMIC, 0);

    initialized = true;
}

void InstancedDrawable::rebuild() {
    for(u32 i = 0; i < transforms.size(); i++) {
        gpuData[i].model = transforms[i].GetModelMat().transpose();
    }

    instanceBuffer.updateData(0,
            count * sizeof(InstanceData), gpuData.data());

    dirty = false;
}

void InstancedDrawable::draw(shared<ShaderProgram> shader, const Mat4D &vp) {
    if (!initialized) { init(); }
    if (dirty) { rebuild(); }

    shader->setMat4(SHADER_VP_SET_UNIFORM, vp);

    if (material != nullptr) {
        shader->setVec3(SHADER_COLOR_UNIFORM, material->color.toRGB());
        material->setMaterial(shader);
    }     

    shader->setVec2(SHADER_UV_SCALE_UNIFORM, uvScale);

    mesh->drawInstanced(instanceBuffer, count);
}

/*
 * Transform
 */
Mat4 Transform::GetModelMat() {
    // Rotations
    float cx = cos(rotation.x);
    float sx = sin(rotation.x);
    float cy = cos(rotation.y);
    float sy = sin(rotation.y);
    float cz = cos(rotation.z);
    float sz = sin(rotation.z);

    // Combined rotation matrix (Z * Y * X)
    float r00 = cy * cz,                r01 = -cy * sz,               r02 = sy;
    float r10 = cx * sz + cz * sx * sy, r11 = cx * cz - sx * sy * sz, r12 = -cy * sx;
    float r20 = sx * sz - cx * cz * sy, r21 = cz * sx + cx * sy * sz, r22 = cx * cy;

    // Combine scale and rotation: scale is diagonal, so rotMat * scaleMat is
    // just each rotation column scaled by the matching scale component.
    return Mat4({
        r00 * scale.x, r01 * scale.y, r02 * scale.z, pos.x,
        r10 * scale.x, r11 * scale.y, r12 * scale.z, pos.y,
        r20 * scale.x, r21 * scale.y, r22 * scale.z, pos.z,
        0.f,           0.f,           0.f,           1.f
    });
}

Mat4D Transform::GetModelMatD() {
    // Rotations
    float cx = cos(rotation.x);
    float sx = sin(rotation.x);
    float cy = cos(rotation.y);
    float sy = sin(rotation.y);
    float cz = cos(rotation.z);
    float sz = sin(rotation.z);

    // Combined rotation matrix (Z * Y * X)
    float r00 = cy * cz,                r01 = -cy * sz,               r02 = sy;
    float r10 = cx * sz + cz * sx * sy, r11 = cx * cz - sx * sy * sz, r12 = -cy * sx;
    float r20 = sx * sz - cx * cz * sy, r21 = cz * sx + cx * sy * sz, r22 = cx * cy;

    // Combine scale and rotation: scale is diagonal, so rotMat * scaleMat is
    // just each rotation column scaled by the matching scale component.
    return Mat4D({
        r00 * scale.x, r01 * scale.y, r02 * scale.z, pos.x,
        r10 * scale.x, r11 * scale.y, r12 * scale.z, pos.y,
        r20 * scale.x, r21 * scale.y, r22 * scale.z, pos.z,
        0.,            0.,            0.,            1.
    });
}
