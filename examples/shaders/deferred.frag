#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D albedoTex;
layout(set=0,binding=1) uniform sampler2D normalTex;
layout(set=0,binding=2) uniform sampler2D depthTex;
layout(push_constant) uniform Camera { mat4 vp; mat4 inverseVp; } camera;
const vec3 eye=vec3(0,2.3,6);
vec2 signNotZero(vec2 v) { return mix(vec2(1),vec2(-1),lessThan(v,vec2(0))); }
vec3 decodeNormal(vec2 encoded) {
    vec2 f=encoded*2.0-1.0;
    vec3 n=vec3(f,1.0-abs(f.x)-abs(f.y));
    if(n.z<0.0) n.xy=(1.0-abs(n.yx))*signNotZero(n.xy);
    return normalize(n);
}
vec3 reconstructPosition(vec2 st,float depth) {
    vec4 p=camera.inverseVp*vec4(st*2.0-1.0,depth,1.0);
    return p.xyz/p.w;
}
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
    vec2 pixel=1.0/vec2(textureSize(depthTex,0));
    float sum=0;
    for(int i=0;i<12;i++) {
        vec2 q=uv+aoOffsets[i]*pixel;
        if(any(lessThan(q,vec2(0))) || any(greaterThan(q,vec2(1)))) continue;
        float depth=textureLod(depthTex,q,0).r;
        if(depth>=1.0) continue;
        vec3 d=reconstructPosition(q,depth)-p;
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
        float depth=textureLod(depthTex,q,0).r;
        if(depth>=1.0) continue;
        vec3 hit=reconstructPosition(q,depth);
        vec3 error=hit-(p+n*0.04+ray*distanceAlong);
        float tolerance=0.12+distanceAlong*0.025;
        vec3 separation=hit-p;
        if(dot(error,error)<tolerance*tolerance && dot(separation,separation)>0.0225) {
            vec3 normal=decodeNormal(textureLod(normalTex,q,0).xy);
            vec4 base=textureLod(albedoTex,q,0);
            return lit(hit,normal,base.rgb,base.a)*(1.0-rough);
        }
    }
    return vec3(0);
}
void main() {
    float depth=texture(depthTex,uv).r;
    if(depth>=1.0) { color=vec4(0.025,0.04,0.07,1); return; }
    vec3 pos=reconstructPosition(uv,depth);
    vec3 n=decodeNormal(texture(normalTex,uv).xy);
    vec4 base=texture(albedoTex,uv);
    float rough=base.a;
    vec3 hdr=lit(pos,n,base.rgb,rough)*ambientOcclusion(pos,n);
    hdr+=reflection(pos,n,rough)*0.25*(1.0-rough);
    color=vec4(pow(hdr/(1.0+hdr),vec3(1.0/2.2)),1);
}
