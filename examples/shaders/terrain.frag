#version 450
layout(location=0) in vec3 worldPosition;
layout(location=1) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D grass;
layout(set=0,binding=1) uniform sampler2D rock;
layout(push_constant) uniform Params { mat4 viewProjection; vec4 originScale; vec4 light; } pc;
void main() {
    vec3 n=normalize(cross(dFdx(worldPosition),dFdy(worldPosition)));
    if(n.y<0.0) n=-n;
    float slope=1.0-clamp(n.y,0.0,1.0);
    vec3 albedo=mix(texture(grass,uv*4.0).rgb,texture(rock,uv*4.0).rgb,smoothstep(0.12,0.55,slope));
    float nl=max(dot(n,normalize(pc.light.xyz)),0.0);
    color=vec4(albedo*(0.1+nl*max(pc.light.w,0.0)),1);
}
