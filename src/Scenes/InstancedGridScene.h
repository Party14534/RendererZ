#ifndef INSTANCED_GRID_SCENE_H
#define INSTANCED_GRID_SCENE_H

#include "../Objects/Scene.h"
#include "../ShaderHandler.h"

// Static instanced test scene: one InstancedDrawable laid out as an N x N x N
// cube of the same mesh. Nothing moves, so after the first frame the instance
// buffer is never re-uploaded (checks that the dirty flag really stays clear).
//
// To swap the mesh, edit makeGridMesh() in InstancedGridScene.cpp. The scene
// measures the mesh and scales/centers it to fit each grid cell, so any mesh
// works without retuning numbers.
Scene instancedGridScene();
void setUpInstancedGridLighting(ShaderHandler& handler);

#endif
