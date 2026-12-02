#ifndef TEST_SCENE_ONE_H
#define TEST_SCENE_ONE_H

#include "../Objects/Scene.h"
#include "../ShaderHandler.h"

Scene testSceneOne();
void setUpLighting(ShaderHandler& handler);
void updateTestSceneOne(double t, ShaderHandler& handler);

#endif
