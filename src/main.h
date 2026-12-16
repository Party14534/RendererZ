#ifndef MAIN_H
#define MAIN_H

#include "Objects/Scene.h"
#include "System/Window.h"
#include "Objects/Primitives.h"
#include "Shaders/Shaders.h"
#include "Input/Input.h"
#include "Objects/Drawable.h"
#include "ShaderHandler.h"
#include "Shaders/Material.h"
#include "System/GraphicsAPI/GraphicsPipeline.h"
#include "Tools/ObjectLoading.h"
#include "Scenes/TestSceneOne.h"
#include "Scenes/ManyLightsScene.h"
#include "Scenes/SponzaScene.h"
#include "Scenes/InstancedScene.h"
#include "Scenes/InstancedGridScene.h"
#include "pipelineItems.h"


void processInput(Window& win, float deltaT);
std::vector<PointVertexAttribute> makeTestPointCloud();
void applyGravity(std::vector<PointVertexAttribute>& points);

#endif
