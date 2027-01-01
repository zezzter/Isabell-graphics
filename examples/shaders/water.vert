#version 450
layout(location=0) in vec3 position;
layout(location=0) out vec3 worldPosition;
layout(location=1) out vec3 worldNormal;
layout(push_constant) uniform Params { mat4 viewProjection; vec4 wave; } pc;
void main() {
    float phase=position.x*pc.wave.z+position.z*pc.wave.z*0.7+pc.wave.x;
    float a=pc.wave.y;
    worldPosition=position;
    worldPosition.y+=a*sin(phase);
    float slope=a*cos(phase)*pc.wave.z;
    worldNormal=normalize(vec3(-slope,1,-slope*0.7));
    gl_Position=pc.viewProjection*vec4(worldPosition,1);
}
