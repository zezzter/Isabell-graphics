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
const vec2 disk[16]=vec2[16](
    vec2(0.1767767,0.0000000),
    vec2(-0.2257721,0.2068259),
    vec2(0.0345579,-0.3937712),
    vec2(0.2845715,0.3711726),
    vec2(-0.5222233,-0.0923734),
    vec2(0.4946950,-0.3146853),
    vec2(-0.1654651,0.6155252),
    vec2(-0.3155624,-0.6075939),
    vec2(0.6846426,0.2500290),
    vec2(-0.7122555,0.2940104),
    vec2(0.3433528,-0.7337294),
    vec2(0.2537323,0.8089313),
    vec2(-0.7647471,-0.4431838),
    vec2(0.8971334,-0.1972351),
    vec2(-0.5475044,0.7787740),
    vec2(-0.1264901,-0.9760893));
void main() {
    vec4 p=texture(positionMap,uv);
    if(p.w<=0.0 || pc.maxDistance<=0.0 || pc.radiusPixels<=0.0 || pc.intensity<=0.0) { color=vec4(0); return; }
    vec3 n=normalize(texture(normalMap,uv).xyz);
    vec3 sum=vec3(0);
    float angle=fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233))+float(pc.frame))*43758.5453)*6.2831853;
    float sn=sin(angle),cs=cos(angle);
    mat2 rotation=mat2(cs,sn,-sn,cs);
    vec2 texel=1.0/vec2(textureSize(positionMap,0));
    const int N=16;
    for(int i=0;i<N;i++) {
        vec2 q=uv+(rotation*disk[i])*max(pc.radiusPixels,0.0)*texel;
        if(any(lessThan(q,vec2(0))) || any(greaterThan(q,vec2(1)))) continue;
        vec4 sampleP=texture(positionMap,q);
        vec3 delta=sampleP.xyz-p.xyz;
        float d2=dot(delta,delta);
        if(sampleP.w<=0.0 || d2<0.000001 || d2>=pc.maxDistance*pc.maxDistance) continue;
        float invDist=inversesqrt(d2);
        vec3 dir=delta*invDist;
        float facing=max(dot(n,dir),0.0);
        if(facing<=0.0) continue;
        vec3 sampleNormal=normalize(textureLod(normalMap,q,0).xyz);
        float weight=facing*max(dot(sampleNormal,-dir),0.0);
        weight*=1.0-(d2*invDist)/pc.maxDistance;
        if(weight<=0.0) continue;
        sum+=texture(directMap,q).rgb*weight;
    }
    color=vec4(sum*(max(pc.intensity,0.0)/float(N))*texture(albedoMap,uv).rgb,1);
}
