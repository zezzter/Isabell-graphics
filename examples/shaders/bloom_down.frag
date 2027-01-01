#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D source;
layout(push_constant) uniform Params { float threshold; uint extractBright; } pc;
vec3 tap(vec2 p) {
    vec3 c=max(texture(source,p).rgb,vec3(0));
    return pc.extractBright!=0u?max(c-vec3(max(pc.threshold,0.0)),vec3(0)):c;
}
void main() {
    vec2 d=0.5/vec2(textureSize(source,0));
    vec3 c=tap(uv+vec2(d.x,d.y))+tap(uv+vec2(-d.x,d.y))+
        tap(uv+vec2(d.x,-d.y))+tap(uv-d);
    color=vec4(c*0.25,1);
}
