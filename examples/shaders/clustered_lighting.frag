#version 450
/* Fullscreen diffuse lighting. Positions and normals are in view space.
   Position alpha is 0 for background. Cluster ranges and indices are std430. */
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D positionMap;
layout(set=0,binding=1) uniform sampler2D normalMap;
layout(set=0,binding=2) uniform sampler2D albedoMap;
layout(std430,set=0,binding=3) readonly buffer Ranges { uvec2 ranges[]; };
layout(std430,set=0,binding=4) readonly buffer Indices { uint indices[]; };
struct Light { vec4 positionRadius; vec4 colorIntensity; };
layout(std430,set=0,binding=5) readonly buffer Lights { Light lights[]; };
layout(push_constant) uniform Params {
    uvec4 grid; /* x,y,z, unused */
    vec4 depth; /* near, far, unused, unused */
} pc;
void main() {
    vec4 p=texture(positionMap,uv);
    if(p.w<=0.0) { color=vec4(0); return; }
    vec3 n=normalize(texture(normalMap,uv).xyz);
    uvec2 xy=min(uvec2(clamp(uv,vec2(0),vec2(0.999999))*vec2(pc.grid.xy)),pc.grid.xy-1u);
    float z=log(max(-p.z,pc.depth.x)/pc.depth.x)/log(pc.depth.y/pc.depth.x);
    uint zi=min(uint(clamp(z,0.0,0.999999)*float(pc.grid.z)),pc.grid.z-1u);
    uvec2 range=ranges[(zi*pc.grid.y+xy.y)*pc.grid.x+xy.x];
    vec3 sum=vec3(0);
    for(uint i=0u;i<range.y;i++) {
        Light l=lights[indices[range.x+i]];
        vec3 delta=l.positionRadius.xyz-p.xyz;
        float d=length(delta),r=l.positionRadius.w;
        if(r<=0.0 || d>=r || d<0.0001) continue;
        float fall=1.0-d/r;
        sum+=l.colorIntensity.rgb*max(l.colorIntensity.w,0.0)*fall*fall*max(dot(n,delta/d),0.0);
    }
    color=vec4(texture(albedoMap,uv).rgb*sum/3.14159265,1);
}
