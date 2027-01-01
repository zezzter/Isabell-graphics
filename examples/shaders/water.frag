#version 450
layout(location=0) in vec3 worldPosition;
layout(location=1) in vec3 worldNormal;
layout(location=0) out vec4 color;
/* Render scene to a separate texture first. Reflection is equirectangular HDR. */
layout(set=0,binding=0) uniform sampler2D scene;
layout(set=0,binding=1) uniform sampler2D environment;
layout(push_constant) uniform Params { mat4 viewProjection; vec4 wave; } pc;
layout(set=0,binding=2) uniform Water { vec4 camera; vec4 tint; vec4 viewport; } water;
void main() {
    vec3 n=normalize(worldNormal),v=normalize(water.camera.xyz-worldPosition);
    float fresnel=0.02+0.98*pow(1.0-max(dot(n,v),0.0),5.0);
    vec3 r=reflect(-v,n);
    vec2 env=vec2(atan(r.z,r.x)/6.2831853+0.5,acos(clamp(r.y,-1.0,1.0))/3.14159265);
    vec2 screen=gl_FragCoord.xy/max(water.viewport.xy,vec2(1));
    vec3 refracted=texture(scene,clamp(screen+n.xz*water.tint.w,vec2(0),vec2(1))).rgb;
    vec3 reflected=texture(environment,env).rgb;
    color=vec4(mix(refracted*water.tint.rgb,reflected,fresnel),1);
}
