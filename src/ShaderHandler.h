#ifndef SHADER_HANDLER_H
#define SHADER_HANDLER_H

#include "System/Window.h"

struct ShaderHandler {
    Window& win; 

    Drawable drawScreen;

    bool showSao = false;
    bool useSao = true;

    // Shaders
    shared<ShaderProgram> dLightShader = nullptr;
    shared<ShaderProgram> gBufferShader = nullptr;
    shared<ShaderProgram> saoPassShader = nullptr;
    shared<ShaderProgram> saoBlurPassShader = nullptr;
    shared<ShaderProgram> lightPassShader = nullptr;

    // Frame Buffers
    GBuffer gBuffer;
    FrameBuffer dLightShadowBuffer;
    FrameBuffer saoBuffer;
    FrameBuffer saoBlurHBuffer;

    // VP Matrices
    Mat4D gBufferVP;
    Mat4D dLightVP;

    // UBOs
    UniformBuffer pointLightUBO;

    // Lighting
    DirLight dLight;
    std::vector<shared<PointLight>> pLights;


    ShaderHandler(Window& win);
    
    // Uniforms
    void setGBufferUniforms();
    void setDLightUniforms();
    void setLightPassUniforms();
    void setSAOPassUniforms();
    void setSAOBlurPassUniforms(Vec2 direction, const Texture& texture);
    void setPointLightUniforms();

    // Lighting
    void calcDLightVP();
    void addPointLight(PointLight p);
    void removePointLight(u32 i);
};

#endif
