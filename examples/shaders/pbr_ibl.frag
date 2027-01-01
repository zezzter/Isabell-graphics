#version 450
const float PI=3.14159265359;
float pow5(float x) { float x2=x*x; return x2*x2*x; }
layout(location=0) in vec3 worldNormal;
layout(location=1) in vec3 worldPosition;
layout(location=0) out vec4 color;
layout(std140,set=0,binding=0) uniform Material {
    vec4 baseColor;
    vec4 surface;
    vec4 light;
    vec4 eye;
} material;
layout(set=0,binding=1) uniform sampler2D irradianceMap;
layout(set=0,binding=2) uniform sampler2D specularMap;
vec2 envUV(vec3 d) {
    d=normalize(d);
    return vec2(atan(d.z,d.x)/(2.0*PI)+0.5,acos(clamp(d.y,-1.0,1.0))/PI);
}
vec2 envBRDF(float rough,float nv) {
    vec4 r=rough*vec4(-1.0,-0.0275,-0.572,0.022)+vec4(1.0,0.0425,1.04,-0.04);
    float a=min(r.x*r.x,exp2(-9.28*nv))*r.x+r.y;
    return vec2(-1.04,1.04)*a+r.zw;
}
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
    return f0+(1.0-f0)*pow5(clamp(1.0-hv,0.0,1.0));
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
    vec3 f0=mix(vec3(0.04),base,metal);
    vec3 ambientF=f0+(max(vec3(1.0-rough),f0)-f0)*pow5(1.0-nv);
    vec3 irradiance=texture(irradianceMap,envUV(n)).rgb;
    vec3 diffuseIBL=irradiance*base*(1.0-ambientF)*(1.0-metal);
    vec3 reflected=reflect(-v,n);
    float lod=rough*float(textureQueryLevels(specularMap)-1);
    vec3 prefiltered=textureLod(specularMap,envUV(reflected),lod).rgb;
    vec2 brdf=envBRDF(rough,nv);
    vec3 ambient=(diffuseIBL+prefiltered*(f0*brdf.x+brdf.y))*material.surface.z;
    color=vec4(direct+ambient,material.baseColor.a);
}
