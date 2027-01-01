#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
void main() {
    float a=max(1.0-dot(uv,uv),0.0);
    color=vec4(1.0,0.42,0.08,a*a);
}
