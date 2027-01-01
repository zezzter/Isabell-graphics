#version 450
layout(location=0) in vec3 worldPosition;
layout(location=1) in vec3 worldNormal;
layout(location=0) out vec4 color;
layout(std140,set=0,binding=0) uniform Cascades {
    mat4 lightVP[4];
    mat4 view;
    vec4 splits;
    vec4 lightDirection;
} csm;
layout(set=0,binding=1) uniform sampler2D shadow0;
layout(set=0,binding=2) uniform sampler2D shadow1;
layout(set=0,binding=3) uniform sampler2D shadow2;
layout(set=0,binding=4) uniform sampler2D shadow3;
float sampleDepth(int i,vec2 uv) {
    if (i==0) return texture(shadow0,uv).r;
    if (i==1) return texture(shadow1,uv).r;
    if (i==2) return texture(shadow2,uv).r;
    return texture(shadow3,uv).r;
}
float visibility(int i,vec3 n,vec3 l) {
    vec4 p=csm.lightVP[i]*vec4(worldPosition,1);
    vec3 q=p.xyz/p.w;
    vec2 uv=q.xy*0.5+0.5;
    if (q.z<0 || q.z>1 || any(lessThan(uv,vec2(0))) || any(greaterThan(uv,vec2(1)))) return 1;
    float bias=max(0.0004,0.0015*(1.0-max(dot(n,l),0.0)));
    vec2 texel=1.0/vec2(textureSize(shadow0,0));
    float sum=0;
    for (int y=-1;y<=1;y++) for (int x=-1;x<=1;x++)
        sum+=q.z-bias<=sampleDepth(i,uv+vec2(x,y)*texel)?1.0:0.0;
    return sum/9.0;
}
void main() {
    vec3 n=normalize(worldNormal),l=normalize(csm.lightDirection.xyz);
    float depth=-(csm.view*vec4(worldPosition,1)).z;
    int i=depth<csm.splits.x?0:depth<csm.splits.y?1:depth<csm.splits.z?2:3;
    float shadow=depth>csm.splits.w?1.0:visibility(i,n,l);
    if (i<3) {
        float start=i==0?0.0:csm.splits[i-1];
        float blend=smoothstep(mix(start,csm.splits[i],0.9),csm.splits[i],depth);
        if (blend>0) shadow=mix(shadow,visibility(i+1,n,l),blend);
    }
    float diffuse=max(dot(n,l),0.0);
    color=vec4(vec3(0.35,0.62,0.85)*(0.2+0.8*diffuse*shadow),1);
}
