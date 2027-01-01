#version 450
/* Screen-space projected decal. Position is world space, alpha 0 is background.
   Enable alpha blending on the target. */
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D worldPosition;
layout(set=0,binding=1) uniform sampler2D decal;
layout(push_constant) uniform Params { mat4 worldToDecal; vec4 tint; } pc;
void main() {
    vec4 p=texture(worldPosition,uv);
    if(p.w<=0.0) discard;
    vec4 local=pc.worldToDecal*vec4(p.xyz,1);
    if(abs(local.w)<0.00001) discard;
    vec3 q=local.xyz/local.w;
    if(any(greaterThan(abs(q),vec3(0.5)))) discard;
    color=texture(decal,q.xz+0.5)*pc.tint;
}
