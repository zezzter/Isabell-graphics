#version 450
const float PI=3.14159265359;
float pow5(float x) { float x2=x*x; return x2*x2*x; }
layout(location=0) in vec3 worldNormal;
layout(location=1) in vec3 worldPosition;
layout(location=2) in vec2 uv;
layout(location=0) out vec4 color;
layout(std140,set=0,binding=0) uniform Material {
    vec4 baseColor; vec4 surface; vec4 light; vec4 eye;
} material;
layout(set=0,binding=1) uniform sampler2D baseMap;
layout(set=0,binding=2) uniform sampler2D normalMap;
layout(set=0,binding=3) uniform sampler2D ormMap;
vec3 mappedNormal(vec3 n) {
    vec3 dp1=dFdx(worldPosition),dp2=dFdy(worldPosition);
    vec2 du1=dFdx(uv),du2=dFdy(uv);
    float det=du1.x*du2.y-du1.y*du2.x;
    if(abs(det)<0.000001) return n;
    vec3 t=(dp1*du2.y-dp2*du1.y)/det;
    t=t-n*dot(n,t);
    if(dot(t,t)<0.000001) return n;
    t=normalize(t);
    vec3 rawB=(-dp1*du2.x+dp2*du1.x)/det;
    vec3 b=normalize(cross(n,t));
    if(dot(b,rawB)<0) b=-b;
    vec3 local=texture(normalMap,uv).xyz*2.0-1.0;
    vec3 result=mat3(t,b,n)*local;
    return dot(result,result)>0.000001?normalize(result):n;
}
float geometry(float nv,float rough) {
    float k=(rough+1.0)*(rough+1.0)/8.0;
    return nv/max(nv*(1.0-k)+k,0.000001);
}
void main() {
    vec4 base=texture(baseMap,uv)*material.baseColor;
    vec3 orm=texture(ormMap,uv).rgb;
    float rough=clamp(orm.g*material.surface.y,0.045,1.0);
    float metal=clamp(orm.b*material.surface.x,0.0,1.0);
    vec3 n=mappedNormal(normalize(worldNormal));
    vec3 v=normalize(material.eye.xyz-worldPosition),l=normalize(material.light.xyz),h=normalize(v+l);
    float nv=max(dot(n,v),0.0),nl=max(dot(n,l),0.0),nh=max(dot(n,h),0.0);
    vec3 f0=mix(vec3(0.04),base.rgb,metal);
    vec3 f=f0+(1.0-f0)*pow5(clamp(1.0-max(dot(h,v),0.0),0.0,1.0));
    float a=rough*rough,a2=a*a,d=nh*nh*(a2-1.0)+1.0;
    float distribution=a2/max(PI*d*d,0.000001);
    vec3 spec=distribution*geometry(nv,rough)*geometry(nl,rough)*f/max(4.0*nv*nl,0.0001);
    vec3 diffuse=(1.0-f)*(1.0-metal)*base.rgb/PI;
    vec3 direct=(diffuse+spec)*nl*material.light.w;
    vec3 ambient=base.rgb*(1.0-metal)*material.surface.z*orm.r;
    color=vec4(direct+ambient,base.a);
}
