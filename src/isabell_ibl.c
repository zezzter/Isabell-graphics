#include "isabell_ibl.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define PI 3.14159265358979323846f
typedef struct V { float x,y,z; } V;
static V add(V a,V b) { return (V){a.x+b.x,a.y+b.y,a.z+b.z}; }
static V mul(V a,float s) { return (V){a.x*s,a.y*s,a.z*s}; }
static float dot(V a,V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
static V cross(V a,V b) { return (V){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
static V norm(V a) { float n=sqrtf(dot(a,a)); return n>0?mul(a,1/n):(V){0,1,0}; }
static V direction(uint32_t x,uint32_t y,uint32_t w,uint32_t h) {
    float phi=(((float)x+0.5f)/w-0.5f)*2*PI, theta=((float)y+0.5f)/h*PI;
    return (V){cosf(phi)*sinf(theta),cosf(theta),sinf(phi)*sinf(theta)};
}
static V sample_env(const float* pixels,uint32_t w,uint32_t h,V d) {
    float u=atan2f(d.z,d.x)/(2*PI)+0.5f, v=acosf(fmaxf(-1,fminf(1,d.y)))/PI;
    float fx=u*w-0.5f,fy=v*h-0.5f; int x=(int)floorf(fx),y=(int)floorf(fy);
    float tx=fx-floorf(fx),ty=fy-floorf(fy); V sum={0};
    for (int j=0;j<2;j++) for (int i=0;i<2;i++) {
        int xx=(x+i)%(int)w; if (xx<0) xx+=(int)w;
        int yy=y+j; if (yy<0) yy=0; if (yy>=(int)h) yy=(int)h-1;
        float k=(i?tx:1-tx)*(j?ty:1-ty);
        const float* p=pixels+((size_t)yy*w+(uint32_t)xx)*4;
        sum=add(sum,mul((V){p[0],p[1],p[2]},k));
    }
    return sum;
}
static float radical(uint32_t x) {
    x=(x<<16)|(x>>16); x=((x&0x55555555u)<<1)|((x&0xAAAAAAAAu)>>1);
    x=((x&0x33333333u)<<2)|((x&0xCCCCCCCCu)>>2);
    x=((x&0x0F0F0F0Fu)<<4)|((x&0xF0F0F0F0u)>>4);
    x=((x&0x00FF00FFu)<<8)|((x&0xFF00FF00u)>>8);
    return (float)x*2.3283064365386963e-10f;
}
static V integrate(const float* pixels,uint32_t w,uint32_t h,V n,float rough,uint32_t samples,int diffuse) {
    V tangent=norm(cross(fabsf(n.y)>0.99f?(V){1,0,0}:(V){0,1,0},n)),bitangent=cross(n,tangent);
    V sum={0}; float weight=0;
    for (uint32_t i=0;i<samples;i++) {
        float a=(float)i/samples,b=radical(i),phi=2*PI*b;
        float cosTheta=diffuse?sqrtf(1-a):sqrtf((1-a)/(1+(rough*rough*rough*rough-1)*a));
        float sinTheta=sqrtf(fmaxf(0,1-cosTheta*cosTheta));
        V hvec=norm(add(add(mul(tangent,cosf(phi)*sinTheta),mul(bitangent,sinf(phi)*sinTheta)),mul(n,cosTheta)));
        V l=diffuse?hvec:norm(add(mul(hvec,2*dot(n,hvec)),mul(n,-1)));
        float k=diffuse?1:fmaxf(dot(n,l),0);
        if (k>0) { sum=add(sum,mul(sample_env(pixels,w,h,l),k)); weight+=k; }
    }
    return weight>0?mul(sum,1/weight):(V){0};
}
void isabellDestroyEnvironment(const IsabellGraphicsDevice* d,IsabellEnvironment* e) {
    if (!e) return;
    isabellDestroySamplerResource(d,e->sampler);
    isabellDestroyImageResource(d,&e->specular); isabellDestroyImageResource(d,&e->irradiance);
    memset(e,0,sizeof(*e));
}
IsabellResult isabellCreateEnvironment(IsabellPhysicalDevice p,const IsabellGraphicsDevice* d,
    uint32_t w,uint32_t h,const float* pixels,uint32_t samples,IsabellEnvironment* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!p || !d || !d->handle || !pixels || !w || !h || w>2048 || h>1024)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    if (samples<16) samples=16; if (samples>1024) samples=1024;
    uint32_t levels=1,x=w,y=h; size_t texels=0;
    while (x>1 || y>1) { x=x>1?x/2:1; y=y>1?y/2:1; ++levels; }
    x=w; y=h;
    for (uint32_t i=0;i<levels;i++) { texels+=(size_t)x*y; x=x>1?x/2:1; y=y>1?y/2:1; }
    uint32_t iw=w<32?w:32, ih=h<16?h:16;
    float* spec=malloc(texels*4*sizeof(float));
    float* irr=malloc((size_t)iw*ih*4*sizeof(float));
    if (!spec || !irr) { free(spec); free(irr); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
    size_t at=0; x=w; y=h;
    for (uint32_t level=0;level<levels;level++) {
        float rough=levels>1?(float)level/(levels-1):0;
        for (uint32_t j=0;j<y;j++) for (uint32_t i=0;i<x;i++) {
            V n=direction(i,j,x,y),v=level?integrate(pixels,w,h,n,rough,samples,0):sample_env(pixels,w,h,n);
            spec[at++]=v.x; spec[at++]=v.y; spec[at++]=v.z; spec[at++]=1;
        }
        x=x>1?x/2:1; y=y>1?y/2:1;
    }
    at=0;
    for (uint32_t j=0;j<ih;j++) for (uint32_t i=0;i<iw;i++) {
        V v=integrate(pixels,w,h,direction(i,j,iw,ih),0,samples,1);
        irr[at++]=v.x; irr[at++]=v.y; irr[at++]=v.z; irr[at++]=1;
    }
    IsabellResult r=isabellCreateTextureRGBA32FLevels(p,d,w,h,levels,spec,texels*4*sizeof(float),&out->specular);
    if (r==ISABELL_SUCCESS) r=isabellCreateTextureRGBA32FLevels(p,d,iw,ih,1,irr,(size_t)iw*ih*4*sizeof(float),&out->irradiance);
    if (r==ISABELL_SUCCESS) r=isabellCreateMipSampler(d,ISABELL_FILTER_LINEAR,levels,&out->sampler);
    free(spec); free(irr);
    if (r!=ISABELL_SUCCESS) isabellDestroyEnvironment(d,out);
    else out->levels=levels;
    return r;
}
IsabellResult isabellCreateIblDescriptors(const IsabellGraphicsDevice* d,const IsabellPbrMaterial* m,
    const IsabellEnvironment* e,IsabellDescriptorResource* out) {
    if (!m || !e || !m->uniform.buffer || !e->irradiance.view || !e->specular.view || !e->sampler)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellDescriptorSetLayoutBinding b[3]={
        {0,ISABELL_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL},
        {1,ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL},
        {2,ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL}};
    IsabellResult r=isabellCreateDescriptorResource(d,b,3,out);
    if (r==ISABELL_SUCCESS) {
        isabellWriteBufferDescriptor(d,out->set,0,ISABELL_DESCRIPTOR_TYPE_UNIFORM_BUFFER,m->uniform.buffer,0,sizeof(IsabellPbrParams));
        isabellWriteTextureDescriptor(d,out->set,1,e->irradiance.view,e->sampler);
        isabellWriteTextureDescriptor(d,out->set,2,e->specular.view,e->sampler);
    }
    return r;
}
