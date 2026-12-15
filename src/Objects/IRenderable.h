#ifndef IRENDERABLE_H
#define IRENDERABLE_H

#include "Math/mat.h"
#include "Shaders/Shaders.h"

struct IRenderable {
    virtual void draw(shared<ShaderProgram> shader, const Mat4D& vp) = 0;
    virtual ~IRenderable() = default;
};

#endif
