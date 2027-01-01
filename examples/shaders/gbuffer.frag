#version 450
layout(location=0) in vec3 worldNormal;
layout(location=1) in vec3 worldPosition;
layout(location=0) out vec4 albedo;
layout(location=1) out vec4 normalRoughness;
layout(location=2) out vec4 position;
void main() {
    vec3 p=worldPosition;
    bool floorSurface=p.y < -0.85;
    float checker=mod(floor(p.x*1.5)+floor(p.z*1.5),2.0);
    vec3 base=floorSurface?mix(vec3(0.12),vec3(0.34),checker):
        mix(vec3(0.65,0.17,0.045),vec3(0.055,0.28,0.65),clamp(p.x*0.2+0.5,0,1));
    albedo=vec4(base,1);
    normalRoughness=vec4(normalize(worldNormal),floorSurface?0.15:0.55);
    position=vec4(p,1);
}
