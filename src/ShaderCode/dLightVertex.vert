#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 5) in mat4 aModel;

uniform mat4 lightSpaceMatrix_z;

void main() {
    gl_Position = lightSpaceMatrix_z * aModel * vec4(aPos, 1.);
}
