#version 450
/* Procedural view-space sphere for the headless clustered renderer example. */
layout(location=0) in vec2 uv;
layout(location=0) out vec4 position;
layout(location=1) out vec4 normal;
layout(location=2) out vec4 albedo;
void main() {
    vec2 ndc=uv*2.0-1.0;
    vec3 ray=normalize(vec3(ndc.x*0.483055*1.5,ndc.y*0.483055,-1));
    vec3 center=vec3(0,0,-3);
    float b=dot(ray,center),disc=b*b-dot(center,center)+1.0;
    if(disc<=0.0) { position=vec4(0); normal=vec4(0); albedo=vec4(0); return; }
    float t=b-sqrt(disc);
    vec3 p=ray*t,n=normalize(p-center);
    position=vec4(p,1); normal=vec4(n,1);
    albedo=vec4(0.65+0.2*cos(n.x*12.0),0.3+0.15*n.y,0.15,1);
}
