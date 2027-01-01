#version 450
layout(location=0) in vec3 position;
layout(location=1) in vec3 previousPosition;
layout(push_constant) uniform Matrices { mat4 current; mat4 previous; } pc;
layout(location=0) out vec4 currentClip;
layout(location=1) out vec4 previousClip;
void main() {
    currentClip=pc.current*vec4(position,1);
    previousClip=pc.previous*vec4(previousPosition,1);
    gl_Position=currentClip;
}
