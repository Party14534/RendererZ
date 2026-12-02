#ifndef MANY_LIGHTS_SCENE_H
#define MANY_LIGHTS_SCENE_H

#include "../Objects/Scene.h"
#include "../ShaderHandler.h"

Scene testManyLightsScene();
void setUpManyPointLights(ShaderHandler& handler);
void updateManyLightsScene(double t, ShaderHandler& handler);

#endif
