#version 450
layout(location=0) in vec3 worldNormal;
layout(location=1) in vec3 worldPosition;
layout(location=0) out vec4 albedo;
layout(location=1) out vec2 encodedNormal;
layout(location=2) out vec4 position;
// Octahedral encoding stores a unit normal in two UNORM channels.
vec2 signNotZero(vec2 v) { return mix(vec2(1),vec2(-1),lessThan(v,vec2(0))); }
vec2 encodeNormal(vec3 n) {
    n/=abs(n.x)+abs(n.y)+abs(n.z);
    vec2 xy=n.z>=0.0?n.xy:(1.0-abs(n.yx))*signNotZero(n.xy);
    return xy*0.5+0.5;
}
void main() {
    vec3 p=worldPosition;
    bool floorSurface=p.y < -0.85;
    float checker=mod(floor(p.x*1.5)+floor(p.z*1.5),2.0);
    vec3 base=floorSurface?mix(vec3(0.12),vec3(0.34),checker):
        mix(vec3(0.65,0.17,0.045),vec3(0.055,0.28,0.65),clamp(p.x*0.2+0.5,0,1));
    albedo=vec4(base,1);
    encodedNormal=encodeNormal(normalize(worldNormal));
    // Alpha carries roughness in [0.5,1], with zero reserved for background.
    position=vec4(p,0.5+0.5*(floorSurface?0.15:0.55));
}
