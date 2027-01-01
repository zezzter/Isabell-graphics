#version 450
const float PI=3.14159265359;
layout(location=0) in vec3 worldNormal;
layout(location=1) in vec3 worldPosition;
layout(location=0) out vec4 color;
layout(std140,set=0,binding=0) uniform Material {
    vec4 baseColor;
    vec4 surface;
    vec4 light;
    vec4 eye;
} material;
float distribution(float nh,float roughness) {
    float a=roughness*roughness, a2=a*a;
    float d=nh*nh*(a2-1.0)+1.0;
    return a2/max(PI*d*d,0.000001);
}
float geometryTerm(float nv,float roughness) {
    float r=roughness+1.0, k=r*r/8.0;
    return nv/max(nv*(1.0-k)+k,0.000001);
}
vec3 fresnel(float hv,vec3 f0) {
    return f0+(1.0-f0)*pow(clamp(1.0-hv,0.0,1.0),5.0);
}
void main() {
    vec3 n=normalize(worldNormal), v=normalize(material.eye.xyz-worldPosition);
    vec3 l=normalize(material.light.xyz), h=normalize(v+l);
    float nv=max(dot(n,v),0.0), nl=max(dot(n,l),0.0);
    float rough=clamp(material.surface.y,0.045,1.0), metal=clamp(material.surface.x,0.0,1.0);
    vec3 base=material.baseColor.rgb;
    vec3 f=fresnel(max(dot(h,v),0.0),mix(vec3(0.04),base,metal));
    float d=distribution(max(dot(n,h),0.0),rough);
    float g=geometryTerm(nv,rough)*geometryTerm(nl,rough);
    vec3 spec=d*g*f/max(4.0*nv*nl,0.0001);
    vec3 diffuse=(1.0-f)*(1.0-metal)*base/PI;
    vec3 direct=(diffuse+spec)*nl*material.light.w;
    vec3 ambient=base*(1.0-metal)*material.surface.z;
    color=vec4(direct+ambient,material.baseColor.a);
}
