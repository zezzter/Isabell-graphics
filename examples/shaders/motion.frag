#version 450
layout(location=0) in vec4 currentClip;
layout(location=1) in vec4 previousClip;
layout(location=0) out vec2 velocity;
void main() {
    if(currentClip.w<=0 || previousClip.w<=0) { velocity=vec2(0); return; }
    velocity=0.5*(currentClip.xy/currentClip.w-previousClip.xy/previousClip.w);
}
