#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D scene;
layout(set=0,binding=1) uniform sampler2D bloom;
layout(push_constant) uniform Params { float intensity; float exposure; } pc;
void main() {
    vec3 hdr=max(texture(scene,uv).rgb+max(pc.intensity,0.0)*texture(bloom,uv).rgb,vec3(0));
    hdr*=max(pc.exposure,0.0);
    color=vec4(hdr/(1.0+hdr),1); /* linear output; use sRGB swapchain conversion */
}
