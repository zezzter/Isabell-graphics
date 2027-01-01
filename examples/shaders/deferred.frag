#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D albedoTex;
layout(set=0,binding=1) uniform sampler2D normalTex;
layout(set=0,binding=2) uniform sampler2D positionTex;
layout(push_constant) uniform Camera { mat4 vp; } camera;
const vec3 eye=vec3(0,2.3,6);
float ambientOcclusion(vec3 p,vec3 n) {
    vec2 pixel=1.0/vec2(textureSize(positionTex,0));
    float sum=0;
    for(int i=0;i<12;i++) {
        float a=float(i)*2.399963;
        vec2 q=uv+vec2(cos(a),sin(a))*pixel*(3.0+float(i)*1.8);
        if(any(lessThan(q,vec2(0))) || any(greaterThan(q,vec2(1)))) continue;
        vec4 s=texture(positionTex,q);
        if(s.w<0.5) continue;
        vec3 d=s.xyz-p;
        float l=length(d);
        sum+=max(dot(n,d/max(l,0.0001))-0.12,0.0)*(1.0-smoothstep(0.05,1.0,l));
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
    for(int i=1;i<=32;i++) {
        float distanceAlong=0.06*float(i)+0.0025*float(i*i);
        vec3 point=p+n*0.04+ray*distanceAlong;
        vec4 clip=camera.vp*vec4(point,1);
        if(clip.w<=0) break;
        vec2 q=clip.xy/clip.w*0.5+0.5;
        if(any(lessThan(q,vec2(0))) || any(greaterThan(q,vec2(1)))) break;
        vec4 hit=texture(positionTex,q);
        if(hit.w>0.5 && length(hit.xyz-point)<0.12+distanceAlong*0.025 && length(hit.xyz-p)>0.15) {
            vec4 nr=texture(normalTex,q);
            vec3 base=texture(albedoTex,q).rgb;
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
