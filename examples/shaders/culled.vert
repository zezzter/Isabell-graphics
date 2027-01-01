#version 450
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(std430,set=0,binding=0) readonly buffer Spheres { vec4 spheres[]; };
layout(std430,set=0,binding=1) readonly buffer Visible { uint ids[]; };
layout(push_constant) uniform Scene { mat4 viewProjection; } scene;
layout(location=0) out vec3 worldNormal;
void main() {
    vec4 sphere=spheres[ids[gl_InstanceIndex]];
    gl_Position=scene.viewProjection*vec4(sphere.xyz+position*(sphere.w*0.57735),1.0);
    worldNormal=normal;
}
