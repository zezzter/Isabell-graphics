#version 450
/* View-space positions, negative Z forward, alpha 0 for background.
   Output is visibility to multiply into direct light only. */
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D viewPosition;
layout(std140,set=0,binding=1) uniform Camera { mat4 projection; };
layout(push_constant) uniform Params {
    vec4 toLight; float lengthView; float thickness; float bias; uint steps;
} pc;
void main() {
    vec4 p=texture(viewPosition,uv);
    float visibility=1.0;
    if (p.w>0.0 && pc.lengthView>0.0 && pc.thickness>0.0 &&
        dot(pc.toLight.xyz,pc.toLight.xyz)>0.000001) {
        vec3 dir=normalize(pc.toLight.xyz);
        uint steps=clamp(pc.steps,1u,64u);
        for (uint i=1u;i<=steps;i++) {
            vec3 ray=p.xyz+dir*(pc.lengthView*float(i)/float(steps));
            vec4 clip=projection*vec4(ray,1);
            if (clip.w<=0.0) break;
            vec2 q=clip.xy/clip.w*0.5+0.5;
            if (any(lessThan(q,vec2(0))) || any(greaterThan(q,vec2(1)))) break;
            vec4 hit=textureLod(viewPosition,q,0);
            float delta=hit.z-ray.z;
            if (hit.w>0.0 && delta>max(pc.bias,0.0) && delta<pc.thickness) {
                visibility=1.0-float(i)/float(steps);
                break;
            }
        }
    }
    color=vec4(visibility,visibility,visibility,1);
}
