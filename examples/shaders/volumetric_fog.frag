#version 450
/* Integrate a world-space density volume along the camera ray. */
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D scene;
layout(set=0,binding=1) uniform sampler2D worldPosition;
layout(set=0,binding=2) uniform sampler3D densityVolume;
layout(set=0,binding=3) uniform sampler2D lightDepth;
layout(std140,set=0,binding=4) uniform Fog {
    mat4 worldToVolume; /* maps world space to [0,1]^3 */
    mat4 worldToLight;  /* Vulkan clip space, depth [0,1] */
    vec4 cameraDensity;
    vec4 lightDirectionG;
    vec4 ambient;
    vec4 lightColor;
} fog;
float visibility(vec3 p) {
    vec4 clip=fog.worldToLight*vec4(p,1);
    if(clip.w<=0.0) return 1.0;
    vec3 q=clip.xyz/clip.w;
    vec2 st=q.xy*0.5+0.5;
    if(any(lessThan(st,vec2(0))) || any(greaterThan(st,vec2(1))) || q.z<0.0 || q.z>1.0) return 1.0;
    return q.z-0.001<=texture(lightDepth,st).r?1.0:0.0;
}
void main() {
    vec4 src=texture(scene,uv), p=texture(worldPosition,uv);
    if(p.w<=0.0) { color=src; return; }
    vec3 ray=p.xyz-fog.cameraDensity.xyz;
    float distanceToSurface=length(ray);
    if(distanceToSurface<0.0001) { color=src; return; }
    vec3 direction=ray/distanceToSurface;
    float g=clamp(fog.lightDirectionG.w,-0.9,0.9);
    float mu=dot(direction,normalize(fog.lightDirectionG.xyz));
    float phase=(1.0-g*g)/(12.56637*pow(max(1.0+g*g-2.0*g*mu,0.001),1.5));
    // Short rays and low density need fewer integration steps.
    int steps=clamp(int(ceil(distanceToSurface*max(fog.cameraDensity.w,0.0)*4.0)),8,32);
    float stepSize=distanceToSurface/float(steps),trans=1.0;
    vec3 scattering=vec3(0);
    for(int i=0;i<steps;i++) {
        vec3 pos=fog.cameraDensity.xyz+direction*(float(i)+0.5)*stepSize;
        vec3 coord=(fog.worldToVolume*vec4(pos,1)).xyz;
        if(any(lessThan(coord,vec3(0))) || any(greaterThan(coord,vec3(1)))) continue;
        float density=max(texture(densityVolume,coord).r*fog.cameraDensity.w,0.0);
        float stepTrans=exp(-density*stepSize);
        vec3 illumination=fog.ambient.rgb+fog.lightColor.rgb*phase*visibility(pos);
        scattering+=trans*(1.0-stepTrans)*illumination;
        trans*=stepTrans;
        if(trans<0.01) break;
    }
    color=vec4(src.rgb*trans+scattering,src.a);
}
