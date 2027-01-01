#version 450
/* Render at output resolution. Velocity is current UV minus previous UV.
   History is output resolution. Jitter is normalized render UV. */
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
    vec2 sampleUV=uv+pc.jitter.xy;
    vec3 current=texture(currentFrame,sampleUV).rgb;
    vec2 velocity=texture(velocityMap,sampleUV).xy;
    vec2 prev=uv-velocity;
    if(pc.valid==0u || any(lessThan(prev,vec2(0))) || any(greaterThan(prev,vec2(1)))) {
        color=vec4(current,1); return;
    }
    vec2 d=1.0/vec2(textureSize(currentFrame,0));
    vec3 lo=current,hi=current;
    const vec2 taps[4]=vec2[4](vec2(-1,0),vec2(1,0),vec2(0,-1),vec2(0,1));
    for(int i=0;i<4;i++) {
        vec3 c=texture(currentFrame,sampleUV+taps[i]*d).rgb;
        lo=min(lo,c); hi=max(hi,c);
    }
    vec3 history=clamp(texture(historyFrame,prev).rgb,lo,hi);
    float weight=clamp(pc.historyWeight,0.0,0.95)*exp(-length(velocity)*32.0);
    color=vec4(mix(current,history,weight),1);
}
