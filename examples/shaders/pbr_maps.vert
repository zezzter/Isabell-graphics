#version 450
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 texcoord;
layout(push_constant) uniform Scene { mat4 mvp; mat4 model; } scene;
layout(location=0) out vec3 worldNormal;
layout(location=1) out vec3 worldPosition;
layout(location=2) out vec2 uv;
void main() {
    gl_Position=scene.mvp*vec4(position,1);
    worldPosition=(scene.model*vec4(position,1)).xyz;
    worldNormal=transpose(inverse(mat3(scene.model)))*normal;
    uv=texcoord;
}
