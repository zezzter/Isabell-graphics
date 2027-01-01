#version 450
layout(location=0) in vec3 position;
layout(push_constant) uniform Light { mat4 lightMVP; } light;
void main() { gl_Position = light.lightMVP * vec4(position, 1.0); }
