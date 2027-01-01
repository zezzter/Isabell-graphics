#version 450
/* Approximate screen-space diffuse bounce. View-space positions and normals;
   position alpha is 0 for background. Scene contains direct lighting in linear HDR. */
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D positionMap;
layout(set=0,binding=1) uniform sampler2D normalMap;
layout(set=0,binding=2) uniform sampler2D albedoMap;
layout(set=0,binding=3) uniform sampler2D directMap;
layout(push_constant) uniform Params { float radiusPixels; float maxDistance; float intensity; uint frame; } pc;
void main() {
    vec4 p=texture(positionMap,uv);
    if(p.w<=0.0 || pc.maxDistance<=0.0) { color=vec4(0); return; }
    vec3 n=normalize(texture(normalMap,uv).xyz);
    vec3 sum=vec3(0);
    float angle=fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233))+float(pc.frame))*43758.5453)*6.2831853;
    vec2 texel=1.0/vec2(textureSize(positionMap,0));
    const int N=16;
    for(int i=0;i<N;i++) {
        float a=angle+float(i)*2.399963;
        float radius=sqrt((float(i)+0.5)/float(N))*max(pc.radiusPixels,0.0);
        vec2 q=uv+vec2(cos(a),sin(a))*radius*texel;
        if(any(lessThan(q,vec2(0))) || any(greaterThan(q,vec2(1)))) continue;
        vec4 sampleP=texture(positionMap,q);
        vec3 delta=sampleP.xyz-p.xyz;
        float dist=length(delta);
        if(sampleP.w<=0.0 || dist<0.001 || dist>=pc.maxDistance) continue;
        vec3 dir=delta/dist;
        vec3 sn=normalize(texture(normalMap,q).xyz);
        float weight=max(dot(n,dir),0.0)*max(dot(sn,-dir),0.0);
        weight*=1.0-dist/pc.maxDistance;
        sum+=texture(directMap,q).rgb*weight;
    }
    color=vec4(sum*(max(pc.intensity,0.0)/float(N))*texture(albedoMap,uv).rgb,1);
}
