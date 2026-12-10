#include "pipelineItems.h"
#include "ShaderHandler.h"
#include "System/GraphicsAPI/GraphicsPipeline.h"

GraphicsPipelineItem getDLightPipelineItem(ShaderHandler& handler) {
    Callback begin = [&handler] {
        glViewport(0, 0, 
                handler.dLightShadowBuffer.width,
                handler.dLightShadowBuffer.height);
        api->setCullFace(false);
        
        handler.dLightShadowBuffer.bind();
        glClear(GL_DEPTH_BUFFER_BIT);


        handler.dLightShader->use();
        handler.dLightShadowBuffer.bind();
        handler.setDLightUniforms();
    };

    Callback end = [&handler] {
        api->setCullFace(true);
        handler.dLightShadowBuffer.unbind();
        glViewport(0, 0, handler.win.width, handler.win.height);
    };


    return GraphicsPipelineItem::Geometry(
            handler.dLightShader,
            begin,
            end,
            handler.dLightVP,
            "DLight");
}

/*
 * PBR
 */
GraphicsPipelineItem getGBufferPipelineItemPBR(ShaderHandler& handler) {
    Callback begin = [&handler] {
        handler.gBuffer.bind();
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        handler.setGBufferUniforms();

        api->setCullFace(true);
    };

    Callback end = [&handler] {
        handler.gBuffer.unbind();
    };


    return GraphicsPipelineItem::Geometry(
            handler.gBufferShader,
            begin,
            end,
            handler.gBufferVP,
            "GBuffer");
}

GraphicsPipelineItem getSAOPipelineItem(ShaderHandler& handler) {
    Callback begin = [&handler] {
        handler.saoBuffer.bind();
        glClear(GL_COLOR_BUFFER_BIT);
        api->setCullFace(false);
        handler.saoPassShader->use();
        handler.setSAOPassUniforms();
    };

    Callback end = [&handler] {
        handler.saoBuffer.unbind();
    };

    return GraphicsPipelineItem::PostProcessing(
            handler.saoPassShader,
            begin,
            end,
            handler.drawScreen,
            "SAO");
}

GraphicsPipelineItem getSAOBlurHPipelineItem(ShaderHandler& handler) {
    Callback begin = [&handler] {
        handler.saoBlurHBuffer.bind();
        glClear(GL_COLOR_BUFFER_BIT);
        handler.setSAOBlurPassUniforms(Vec2(1., 0.), handler.saoBuffer.tex);
    };

    Callback end = [&handler] {
        handler.saoBlurHBuffer.unbind();
    };

    return GraphicsPipelineItem::PostProcessing(
            handler.saoBlurPassShader,
            begin,
            end,
            handler.drawScreen,
            "SAO Blur");
}

GraphicsPipelineItem getSAOBlurPipelineItem(ShaderHandler& handler) {
    Callback begin = [&handler] {
        handler.saoBuffer.bind();
        glClear(GL_COLOR_BUFFER_BIT);
        handler.setSAOBlurPassUniforms(Vec2(0., 1.), handler.saoBlurHBuffer.tex);
    };

    Callback end = [&handler] {
        handler.saoBuffer.unbind();
    };

    return GraphicsPipelineItem::PostProcessing(
            handler.saoBlurPassShader,
            begin,
            end,
            handler.drawScreen,
            "SAO Blur 2");
}

GraphicsPipelineItem getLightPassPipelineItemPBR(ShaderHandler& handler) {
    Callback begin = [&handler] {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        handler.setLightPassUniforms();
    };

    Callback end = [&handler] {
        api->setCullFace(false);
    };

    return GraphicsPipelineItem::PostProcessing(
            handler.lightPassShader,
            begin,
            end,
            handler.drawScreen,
            "Light Pass");
}
