#version 450
/* Single-pass, local HDR bloom and tone mapping. For large halos use a
   downsample/upsample chain in the application. */
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D scene;
layout(push_constant) uniform Material { vec4 tint; } material;
vec3 bright(vec2 p) { return max(texture(scene,p).rgb-vec3(0.65),vec3(0)); }
void main() {
    vec2 d=2.0/vec2(textureSize(scene,0));
    vec3 bloom=bright(uv)*4.0;
    bloom+=2.0*(bright(uv+vec2(d.x,0))+bright(uv-vec2(d.x,0))+
                bright(uv+vec2(0,d.y))+bright(uv-vec2(0,d.y)));
    bloom+=bright(uv+d)+bright(uv-d)+bright(uv+vec2(d.x,-d.y))+bright(uv+vec2(-d.x,d.y));
    vec3 hdr=max(texture(scene,uv).rgb+0.35*bloom/16.0,vec3(0));
    color=vec4(hdr/(1.0+hdr),1)*material.tint;
}
