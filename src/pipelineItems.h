#ifndef PIPELINE_ITEMS
#define PIPELINE_ITEMS

#include "ShaderHandler.h"
#include "System/GraphicsAPI/GraphicsPipeline.h"

GraphicsPipelineItem getDLightPipelineItem(ShaderHandler& handler);
GraphicsPipelineItem getSAOPipelineItem(ShaderHandler& handler);
GraphicsPipelineItem getSAOBlurHPipelineItem(ShaderHandler& handler);
GraphicsPipelineItem getSAOBlurPipelineItem(ShaderHandler& handler);

// OLD
GraphicsPipelineItem getGBufferPipelineItem(ShaderHandler& handler);
GraphicsPipelineItem getLightPassPipelineItem(ShaderHandler& handler);

// NEW
GraphicsPipelineItem getGBufferPipelineItemPBR(ShaderHandler& handler);
GraphicsPipelineItem getLightPassPipelineItemPBR(ShaderHandler& handler);

#endif
