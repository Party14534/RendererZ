#version 330

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;
layout(location = 3) in vec3 aTangent;
layout(location = 4) in vec3 aBitangent;
layout (location = 5) in mat4 aModel;

out vec2 TexCoord;
out vec3 FragPos;
out mat3 TBN;

uniform mat4 vp_z;
uniform vec2 uvScale_z;

void main()
{
    gl_Position = vp_z * aModel * vec4(aPos, 1.0);
    FragPos = vec3(aModel * vec4(aPos, 1.0));
    TexCoord = aTexCoord * uvScale_z;

    vec3 T = normalize(vec3(aModel * vec4(aTangent, 0.)));
    vec3 B = normalize(vec3(aModel * vec4(aBitangent, 0.)));
    vec3 N = normalize(vec3(aModel * vec4(aNormal, 0.)));
    TBN = mat3(T, B, N);
}
