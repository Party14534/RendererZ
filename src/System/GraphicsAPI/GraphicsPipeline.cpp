#include "GraphicsPipeline.h"
#include "System/GraphicsAPI/GraphicsAPI.h"
#include <vector>

#define DEBUG_RENDERER_Z

/*
 * Pipeline
 */

GraphicsPipeline::GraphicsPipeline(
        std::span<GraphicsPipelineItem>& items,
        shared<GraphicsAPI> api) :
    items(items) 
{ 
    TimeQueries.reserve(items.size());
    for (u32 i = 0; i < items.size(); i++) {
        TimeQueries.emplace_back(TIME_ELAPSED, api);
    }
}

void GraphicsPipeline::runPipeline(std::span<IRenderable*> targets) {
    u32 index = 0;
    for(auto& item : items) {
        item.program->use();

        // If in debug mode save shader program execution time
        #ifdef DEBUG_RENDERER_Z
        TimeQueries[index].beginQuery(api);
        #endif

        // Bind uniforms, framebuffers, etc.
        // Set viewport and clear needed buffers
        // Return a view and projection matrix
        item.beginCallback();

        bool isGeometry = item.drawType == GEOMETRY;

        if (isGeometry) {
            for (auto& target : item.usingDefaultTargets
                        ? targets
                        : item.pipelineTarget.targets)
            {
                target->draw(item.program, *item.VP);
            }
        } else {
            item.pipelineTarget.target->drawLightPass(item.program);
        }

        // Stop collecting data and write last frames data
        #ifdef DEBUG_RENDERER_Z
        u64 retVal = TimeQueries[index].getResult(api);
        item.executionTime = TimeQueries[index].isFirstFrame 
            ? -1. 
            : (double)retVal / 1000000.0;

        TimeQueries[index].endQuery(api);
        #endif

        item.endCallback();

        index++;
    }

    for(auto& query : TimeQueries) { query.isFirstFrame = false; }
}

/*
 * Pipeline Item
 */
GraphicsPipelineItem::GraphicsPipelineItem(
        shared<ShaderProgram> program,
        Callback begin, Callback end,
        PipelineItemTarget target,
        PipelineItemType drawType, const Mat4D* vp,
        std::string name) :
    program(program), beginCallback(begin), endCallback(end),
    pipelineTarget(target), drawType(drawType), VP(vp), name(name)
{ }

GraphicsPipelineItem GraphicsPipelineItem::PostProcessing (
        shared<ShaderProgram> program,
        Callback begin, Callback end, Drawable& target,
        std::string name)
{
    PipelineItemTarget t = PipelineItemTarget {
        .target = &target
    };

    return GraphicsPipelineItem (
            program, begin, end,
            PipelineItemTarget { .target = &target },
            POST_PROCESSING, nullptr, name);
}

GraphicsPipelineItem GraphicsPipelineItem::Geometry (
        shared<ShaderProgram> program,
        Callback begin, Callback end,
        const Mat4D& VP, std::string name)
{
    GraphicsPipelineItem item = GraphicsPipelineItem (
            program, begin, end,
            {}, GEOMETRY, &VP, name);

    item.usingDefaultTargets = true;

    return item;
}

GraphicsPipelineItem GraphicsPipelineItem::Geometry (
        shared<ShaderProgram> program,
        Callback begin, Callback end, std::span<IRenderable*> targets,
        const Mat4D& VP, std::string name)
{
    return GraphicsPipelineItem (
            program, begin, end,
            PipelineItemTarget {.targets = targets},
            GEOMETRY, &VP, name);
}
