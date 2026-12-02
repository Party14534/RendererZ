#ifndef SPONZA_SCENE_H
#define SPONZA_SCENE_H

#include "../Objects/Drawable.h"
#include "../ShaderHandler.h"

shared<ComplexDrawable> loadSponza();
void setUpSponzaLighting(ShaderHandler& handler);
void updateSponzaScene(double t, ShaderHandler& handler);

#endif
