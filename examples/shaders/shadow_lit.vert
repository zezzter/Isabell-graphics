#version 450
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(push_constant) uniform Matrices { mat4 mvp; mat4 lightMVP; } matrices;
layout(location=0) out vec4 lightPosition;
layout(location=1) out vec3 surfaceNormal;
void main() {
    gl_Position = matrices.mvp * vec4(position, 1.0);
    lightPosition = matrices.lightMVP * vec4(position, 1.0);
    surfaceNormal = normal;
}
