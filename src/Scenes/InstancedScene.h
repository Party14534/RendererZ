#ifndef INSTANCED_SCENE_H
#define INSTANCED_SCENE_H

#include "../Objects/Scene.h"
#include "../ShaderHandler.h"

// Test scene for the instanced rendering path:
//  - a plain Drawable floor (instance count 1, goes through Drawable::draw)
//  - an asteroid swarm: one InstancedDrawable, thousands of bunnies
//  - a second, smaller InstancedDrawable that SHARES the swarm's Mesh but has
//    its own material and instance buffer (checks that Mesh::drawInstanced
//    re-points the shared VAO correctly)
Scene instancedTestScene();
void setUpInstancedLighting(ShaderHandler& handler);
void updateInstancedScene(double t, ShaderHandler& handler);

#endif
