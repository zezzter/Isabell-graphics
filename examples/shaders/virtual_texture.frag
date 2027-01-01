#version 450
/* Page table is an integer texture with one mip per virtual mip.
   RG = physical atlas tile coordinates, B = resident flag.
   Atlas tiles include a gutter on every side. */
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(set=0,binding=0) uniform usampler2D pageTable;
layout(set=0,binding=1) uniform sampler2D atlas;
layout(push_constant) uniform Params {
    vec4 dimensions; /* virtual texel width, height, tile size, gutter */
    vec4 atlasInfo; /* atlas width, height, max virtual mip, unused */
} pc;
void main() {
    vec2 virtualSize=max(pc.dimensions.xy,vec2(1));
    float tile=max(pc.dimensions.z,1.0),gutter=max(pc.dimensions.w,0.0);
    vec2 coord=clamp(uv,vec2(0),vec2(0.999999));
    vec2 dx=dFdx(uv)*virtualSize,dy=dFdy(uv)*virtualSize;
    float footprint=max(length(dx),length(dy));
    int last=min(int(pc.atlasInfo.z),textureQueryLevels(pageTable)-1);
    int mip=clamp(int(floor(log2(max(footprint,1.0)))),0,max(last,0));
    for(int level=mip;level<=last;level++) {
        ivec2 grid=textureSize(pageTable,level);
        vec2 texels=max(virtualSize/exp2(float(level)),vec2(1));
        vec2 pixel=coord*texels;
        ivec2 page=clamp(ivec2(floor(pixel/tile)),ivec2(0),grid-1);
        uvec4 entry=texelFetch(pageTable,page,level);
        if(entry.b==0u) continue;
        vec2 local=clamp(pixel-vec2(page)*tile,vec2(0),vec2(tile));
        vec2 atlasPixel=vec2(entry.rg)*(tile+2.0*gutter)+gutter+local;
        color=textureLod(atlas,atlasPixel/max(pc.atlasInfo.xy,vec2(1)),0);
        return;
    }
    color=vec4(1,0,1,1); /* missing page and no resident ancestor */
}
