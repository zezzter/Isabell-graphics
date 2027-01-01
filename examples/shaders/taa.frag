#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D currentFrame;
layout(set=0,binding=1) uniform sampler2D historyFrame;
layout(set=0,binding=2) uniform sampler2D velocityMap;
layout(push_constant) uniform Params {
    vec4 jitter;
    float historyWeight;
    uint valid;
    vec2 padding;
} pc;
void main() {
    vec3 current=texture(currentFrame,uv).rgb;
    if(pc.valid==0u) { color=vec4(current,1); return; }
    vec2 velocity=texture(velocityMap,uv).xy;
    vec2 prevUV=uv-velocity+pc.jitter.zw-pc.jitter.xy;
    if(any(lessThan(prevUV,vec2(0))) || any(greaterThan(prevUV,vec2(1)))) {
        color=vec4(current,1); return;
    }
    vec2 texel=1.0/vec2(textureSize(currentFrame,0));
    vec3 lo=current,hi=current;
    // Cross neighborhood: center is already available, so use four taps.
    const vec2 taps[4]=vec2[4](vec2(-1,0),vec2(1,0),vec2(0,-1),vec2(0,1));
    for(int i=0;i<4;i++) {
        vec3 c=texture(currentFrame,uv+taps[i]*texel).rgb;
        lo=min(lo,c); hi=max(hi,c);
    }
    vec3 history=clamp(texture(historyFrame,prevUV).rgb,lo,hi);
    float weight=clamp(pc.historyWeight,0.0,0.98);
    color=vec4(mix(current,history,weight),1);
}
