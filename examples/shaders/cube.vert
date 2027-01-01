#version 450
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(push_constant) uniform Scene { mat4 mvp; mat4 model; } scene;
layout(location=0) out vec3 worldNormal;
void main() {
    gl_Position = scene.mvp * vec4(position, 1.0);
    worldNormal = mat3(scene.model) * normal;
}
