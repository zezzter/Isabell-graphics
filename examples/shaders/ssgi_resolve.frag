#version 450
/* Bilateral upsample for a half-resolution SSGI buffer. Position is the
   original view-space G-buffer with alpha zero for background. */
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D lowGi;
layout(set=0,binding=1) uniform sampler2D positionMap;
layout(set=0,binding=2) uniform sampler2D normalMap;
layout(push_constant) uniform Params { float depthScale; float normalPower; vec2 padding; } pc;
void main() {
    vec4 p=textureLod(positionMap,uv,0);
    if(p.w<=0.0) { color=vec4(0); return; }
    vec3 n=normalize(textureLod(normalMap,uv,0).xyz);
    ivec2 size=textureSize(lowGi,0);
    vec2 at=uv*vec2(size)-0.5;
    ivec2 origin=ivec2(floor(at));
    vec2 frac=fract(at);
    vec3 sum=vec3(0); float total=0.0;
    for(int y=0;y<2;y++) for(int x=0;x<2;x++) {
        ivec2 texel=clamp(origin+ivec2(x,y),ivec2(0),size-1);
        vec2 q=(vec2(texel)+0.5)/vec2(size);
        vec4 sampleP=textureLod(positionMap,q,0);
        if(sampleP.w<=0.0) continue;
        vec3 sn=normalize(textureLod(normalMap,q,0).xyz);
        float spatial=(x==0?1.0-frac.x:frac.x)*(y==0?1.0-frac.y:frac.y);
        float w=spatial*exp(-abs(sampleP.z-p.z)*max(pc.depthScale,0.0));
        w*=pow(max(dot(n,sn),0.0001),max(pc.normalPower,0.0));
        sum+=texelFetch(lowGi,texel,0).rgb*w; total+=w;
    }
    color=vec4(total>0.00001?sum/total:vec3(0),1);
}
