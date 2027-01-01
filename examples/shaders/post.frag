#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D scene;
layout(push_constant) uniform Material { vec4 tint; } material;
vec3 bright(vec2 p) {
    vec3 c = texture(scene, p).rgb;
    return max(c - vec3(0.65), vec3(0.0));
}
void main() {
    vec2 d = 2.0 / vec2(textureSize(scene, 0));
    vec3 bloom = (bright(uv + vec2(d.x,0)) + bright(uv - vec2(d.x,0)) +
                  bright(uv + vec2(0,d.y)) + bright(uv - vec2(0,d.y))) * 0.25;
    vec3 hdr = texture(scene, uv).rgb + 0.35 * bloom;
    color = vec4(hdr / (vec3(1.0) + hdr), 1.0) * material.tint;
}
