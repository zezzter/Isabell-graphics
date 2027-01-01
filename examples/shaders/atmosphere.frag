#version 450
/* Analytic sky approximation. ray direction is reconstructed from inverse
   view-projection. Render a fullscreen triangle with depth writes disabled. */
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(push_constant) uniform Params {
    mat4 inverseViewProjection;
    vec4 camera;
    vec4 sun; /* xyz toward sun, w intensity */
} pc;
void main() {
    vec4 farP=pc.inverseViewProjection*vec4(uv*2.0-1.0,1,1);
    vec3 ray=normalize(farP.xyz-pc.camera.xyz*farP.w);
    vec3 sunDir=normalize(pc.sun.xyz);
    float elevation=clamp(ray.y*0.5+0.5,0.0,1.0);
    vec3 horizon=vec3(0.55,0.72,0.95),zenith=vec3(0.055,0.18,0.48);
    vec3 sky=mix(horizon,zenith,pow(elevation,0.65));
    float mu=max(dot(ray,sunDir),0.0);
    sky+=vec3(1.0,0.78,0.48)*max(pc.sun.w,0.0)*(0.08*pow(mu,64.0)+smoothstep(0.9997,0.9999,mu));
    color=vec4(sky,1);
}
