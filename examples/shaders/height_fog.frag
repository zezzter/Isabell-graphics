#version 450
/* Single-scattering approximation with exponential height density. Position
   buffer stores world position and alpha=1 for geometry. Background is unchanged. */
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D scene;
layout(set=0,binding=1) uniform sampler2D worldPosition;
layout(push_constant) uniform Params {
    vec4 cameraDensity; /* xyz camera, w density at base height */
    vec4 fogHeight; /* rgb scattering color, w base height */
    vec4 sunFalloff; /* xyz direction toward sun, w height falloff */
    vec4 sunColor; /* rgb sun scattering, w anisotropy */
} pc;
void main() {
    vec4 src=texture(scene,uv),p=texture(worldPosition,uv);
    if(p.w<=0.0) { color=src; return; }
    vec3 ray=p.xyz-pc.cameraDensity.xyz;
    float dist=length(ray);
    if(dist<0.0001) { color=src; return; }
    float optical=0.0;
    for(int i=0;i<16;i++) {
        float y=pc.cameraDensity.y+ray.y*(float(i)+0.5)/16.0;
        optical+=max(pc.cameraDensity.w,0.0)*exp(clamp(-(y-pc.fogHeight.w)*max(pc.sunFalloff.w,0.0),-40.0,20.0));
    }
    optical*=dist/16.0;
    float trans=exp(-min(optical,80.0));
    float g=clamp(pc.sunColor.w,-0.9,0.9);
    float mu=dot(ray/dist,normalize(pc.sunFalloff.xyz));
    float phase=(1.0-g*g)/(12.56637*pow(max(1.0+g*g-2.0*g*mu,0.001),1.5));
    vec3 scatter=pc.fogHeight.rgb+pc.sunColor.rgb*phase;
    color=vec4(src.rgb*trans+scatter*(1.0-trans),src.a);
}
