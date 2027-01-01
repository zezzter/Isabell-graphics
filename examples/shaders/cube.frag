#version 450
layout(location=0) in vec3 worldNormal;
layout(location=0) out vec4 color;
void main() {
    float diffuse = max(dot(normalize(worldNormal), normalize(vec3(0.5, 0.8, 1.0))), 0.0);
    color = vec4(vec3(0.20, 0.55, 0.95) * (0.18 + 0.82 * diffuse), 1.0);
}
