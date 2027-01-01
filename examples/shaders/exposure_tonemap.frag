#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D hdr;
layout(std430,set=0,binding=1) readonly buffer Exposure { float exposure; };
void main() {
    vec3 c=max(texture(hdr,uv).rgb,vec3(0))*max(exposure,0.0);
    color=vec4(c/(1.0+c),1); /* linear output for an sRGB target */
}
