#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D albedoTex;
layout(set=0,binding=1) uniform sampler2D normalTex;
layout(set=0,binding=2) uniform sampler2D positionTex;
layout(push_constant) uniform Camera { mat4 vp; } camera;
const vec3 eye=vec3(0,2.3,6);
// Fixed spiral offsets in pixels avoid per-fragment trigonometry.
const vec2 aoOffsets[12]=vec2[12](
    vec2(3.000000,0.000000),
    vec2(-3.539370,3.242354),
    vec2(0.577007,-6.574729),
    vec2(5.110891,6.666243),
    vec2(-10.044079,-1.776647),
    vec2(10.125056,-6.440748),
    vec2(-3.582521,13.326873),
    vec2(-7.190172,-13.844184),
    vec2(16.344202,5.968842),
    vec2(-17.747420,7.325920),
    vec2(8.900722,-19.020440),
    vec2(6.823727,21.754925));
float ambientOcclusion(vec3 p,vec3 n) {
    vec2 pixel=1.0/vec2(textureSize(positionTex,0));
    float sum=0;
    for(int i=0;i<12;i++) {
        vec2 q=uv+aoOffsets[i]*pixel;
        if(any(lessThan(q,vec2(0))) || any(greaterThan(q,vec2(1)))) continue;
        vec4 sampleP=textureLod(positionTex,q,0);
        if(sampleP.w<0.5) continue;
        vec3 d=sampleP.xyz-p;
        float d2=dot(d,d);
        if(d2<0.00000001 || d2>=1.0) continue;
        float facing=dot(n,d)*inversesqrt(d2);
        if(facing<=0.12) continue;
        sum+=max(facing-0.12,0.0)*(1.0-smoothstep(0.05,1.0,sqrt(d2)));
    }
    return clamp(1.0-sum/6.0,0.15,1.0);
}
vec3 lit(vec3 p,vec3 n,vec3 base,float rough) {
    vec3 l=normalize(vec3(0.5,1,0.7)),v=normalize(eye-p),h=normalize(l+v);
    float diffuse=max(dot(n,l),0.0);
    float spec=pow(max(dot(n,h),0.0),mix(128.0,4.0,rough));
    return base*(0.13+2.0*diffuse)+vec3(spec*diffuse*0.5);
}
vec3 reflection(vec3 p,vec3 n,float rough) {
    vec3 ray=reflect(normalize(p-eye),n);
    // Transform the origin and direction once for the whole ray.
    vec4 clipOrigin=camera.vp*vec4(p+n*0.04,1);
    vec4 clipRay=camera.vp*vec4(ray,0);
    for(int i=1;i<=32;i++) {
        float distanceAlong=float(i)*(0.06+0.0025*float(i));
        vec4 clip=clipOrigin+clipRay*distanceAlong;
        if(clip.w<=0) break;
        vec2 q=clip.xy/clip.w*0.5+0.5;
        if(any(lessThan(q,vec2(0))) || any(greaterThan(q,vec2(1)))) break;
        vec4 hit=textureLod(positionTex,q,0);
        if(hit.w<0.5) continue;
        vec3 error=hit.xyz-(p+n*0.04+ray*distanceAlong);
        float tolerance=0.12+distanceAlong*0.025;
        vec3 separation=hit.xyz-p;
        if(dot(error,error)<tolerance*tolerance && dot(separation,separation)>0.0225) {
            vec4 nr=textureLod(normalTex,q,0);
            vec3 base=textureLod(albedoTex,q,0).rgb;
            return lit(hit.xyz,normalize(nr.xyz),base,nr.w)*(1.0-rough);
        }
    }
    return vec3(0);
}
void main() {
    vec4 pos=texture(positionTex,uv);
    if(pos.w<0.5) { color=vec4(0.025,0.04,0.07,1); return; }
    vec4 nr=texture(normalTex,uv);
    vec3 n=normalize(nr.xyz),base=texture(albedoTex,uv).rgb;
    vec3 hdr=lit(pos.xyz,n,base,nr.w)*ambientOcclusion(pos.xyz,n);
    hdr+=reflection(pos.xyz,n,nr.w)*0.25*(1.0-nr.w);
    color=vec4(pow(hdr/(1.0+hdr),vec3(1.0/2.2)),1);
}
