#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D scene;
layout(set=0,binding=1) uniform sampler2D velocityMap;
layout(push_constant) uniform Params { float shutter; float maxUv; uint samples; float padding; } pc;
void main() {
    vec2 velocity=texture(velocityMap,uv).xy*max(pc.shutter,0.0);
    float len=length(velocity);
    if(len>max(pc.maxUv,0.0) && len>0.0) velocity*=max(pc.maxUv,0.0)/len;
    uint count=clamp(pc.samples,1u,16u);
    vec3 sum=vec3(0);
    for(uint i=0u;i<count;i++) {
        float t=(float(i)+0.5)/float(count)-0.5;
        sum+=texture(scene,clamp(uv+velocity*t,vec2(0),vec2(1))).rgb;
    }
    color=vec4(sum/float(count),1);
}
