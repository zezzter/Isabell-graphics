#version 450
struct Particle { vec4 positionLife; vec4 velocity; };
layout(std430,set=0,binding=0) readonly buffer Particles { Particle particles[]; };
layout(push_constant) uniform Camera { mat4 vp; vec4 params; } camera;
layout(location=0) out vec2 uv;
const vec2 corners[6]=vec2[6](vec2(-1,-1),vec2(1,-1),vec2(1,1),vec2(-1,-1),vec2(1,1),vec2(-1,1));
void main() {
    Particle p=particles[gl_InstanceIndex];
    vec4 center=camera.vp*vec4(p.positionLife.xyz,1);
    vec2 corner=corners[gl_VertexIndex];
    gl_Position=center;
    gl_Position.xy+=corner*camera.params.x*vec2(length(vec3(camera.vp[0][0],camera.vp[1][0],camera.vp[2][0])),length(vec3(camera.vp[0][1],camera.vp[1][1],camera.vp[2][1])));
    uv=corner;
}
