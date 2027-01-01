#version 450
layout(location=0) in vec4 lightPosition;
layout(location=1) in vec3 surfaceNormal;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform sampler2D shadowMap;
void main() {
    float visibility = 1.0;
    if (lightPosition.w > 0.0) {
        vec3 p = lightPosition.xyz / lightPosition.w;
        vec2 uv = p.xy * 0.5 + 0.5;
        if (p.z >= 0.0 && p.z <= 1.0 && all(greaterThanEqual(uv,vec2(0))) && all(lessThanEqual(uv,vec2(1)))) {
            vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));
            float sum = 0.0;
            for (int y=-1;y<=1;y++) for (int x=-1;x<=1;x++) {
                float z = texture(shadowMap, uv + vec2(x,y)*texel).r;
                sum += p.z - 0.0015 <= z ? 1.0 : 0.0;
            }
            visibility = sum / 9.0;
        }
    }
    float diffuse = max(dot(normalize(surfaceNormal), normalize(vec3(0.5,0.8,1.0))),0.0);
    color = vec4(vec3(0.25,0.65,1.0) * (0.18 + 0.82 * diffuse * visibility), 1.0);
}
