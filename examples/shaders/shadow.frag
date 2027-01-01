#version 450
// Render to R32_SFLOAT with a depth attachment enabled.
layout(location=0) out float depth;
void main() { depth = gl_FragCoord.z; }
