#version 450
/* Accumulate a lower-resolution bloom level with the existing higher level. */
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D lowLevel;
layout(set=0,binding=1) uniform sampler2D highLevel;
layout(push_constant) uniform Params { float scatter; } pc;
void main() {
    vec2 d=1.0/vec2(textureSize(lowLevel,0));
    vec3 b=texture(lowLevel,uv).rgb*4.0;
    b+=2.0*(texture(lowLevel,uv+vec2(d.x,0)).rgb+texture(lowLevel,uv-vec2(d.x,0)).rgb+
        texture(lowLevel,uv+vec2(0,d.y)).rgb+texture(lowLevel,uv-vec2(0,d.y)).rgb);
    b+=texture(lowLevel,uv+d).rgb+texture(lowLevel,uv-d).rgb+
        texture(lowLevel,uv+vec2(d.x,-d.y)).rgb+texture(lowLevel,uv+vec2(-d.x,d.y)).rgb;
    color=vec4(mix(texture(highLevel,uv).rgb,b/16.0,clamp(pc.scatter,0.0,1.0)),1);
}
