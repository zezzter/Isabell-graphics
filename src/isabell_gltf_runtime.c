#include "isabell_gltf_runtime.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>

typedef struct PlayerClock { int32_t clip; float time,speed; int loop; } PlayerClock;
struct IsabellGltfPlayer {
    const IsabellGltfScene* scene;
    PlayerClock current,next;
    float fade,elapsed;
    IsabellJointPose *a,*b,*blended;
    IsabellMat4 *world,*scratch;
    size_t *offset,total;
    float *weightsA,*weightsB,*weights;
};
static void* alloc_array(size_t n,size_t size) {
    return n && n<=SIZE_MAX/size?calloc(n,size):NULL;
}
void isabellDestroyGltfPlayer(IsabellGltfPlayer* p) {
    if (!p) return;
    free(p->a); free(p->b); free(p->blended); free(p->world); free(p->scratch);
    free(p->offset); free(p->weightsA); free(p->weightsB); free(p->weights); free(p);
}
static int sample(IsabellGltfPlayer* p,PlayerClock clock,IsabellJointPose* poses,
    IsabellMat4* world,float* weights) {
    const IsabellGltfScene* s=p->scene;
    if (!isabellEvaluateGltfScene(s,clock.clip,clock.time,clock.loop,poses,world,s->nodeCount)) return 0;
    for (size_t i=0;i<s->nodeCount;i++) if (s->nodes[i].morphWeightCount &&
        !isabellEvaluateGltfMorphWeights(s,clock.clip,clock.time,clock.loop,(uint32_t)i,
            weights+p->offset[i],s->nodes[i].morphWeightCount)) return 0;
    return 1;
}
IsabellGltfPlayer* isabellCreateGltfPlayer(const IsabellGltfScene* s) {
    if (!s || !s->nodeCount || !s->nodes || !s->order || s->nodeCount==SIZE_MAX) return NULL;
    IsabellGltfPlayer* p=calloc(1,sizeof(*p)); if (!p) return NULL;
    p->scene=s; p->current.clip=-1; p->current.speed=1;
    p->a=alloc_array(s->nodeCount,sizeof(*p->a)); p->b=alloc_array(s->nodeCount,sizeof(*p->b));
    p->blended=alloc_array(s->nodeCount,sizeof(*p->blended));
    p->world=alloc_array(s->nodeCount,sizeof(*p->world)); p->scratch=alloc_array(s->nodeCount,sizeof(*p->scratch));
    p->offset=alloc_array(s->nodeCount+1,sizeof(*p->offset));
    if (!p->a || !p->b || !p->blended || !p->world || !p->scratch || !p->offset) goto fail;
    for (size_t i=0;i<s->nodeCount;i++) {
        size_t n=s->nodes[i].morphWeightCount;
        if (n>SIZE_MAX-p->total) goto fail;
        p->offset[i]=p->total; p->total+=n;
    }
    p->offset[s->nodeCount]=p->total;
    if (p->total) {
        p->weightsA=alloc_array(p->total,sizeof(float)); p->weightsB=alloc_array(p->total,sizeof(float));
        p->weights=alloc_array(p->total,sizeof(float));
        if (!p->weightsA || !p->weightsB || !p->weights) goto fail;
    }
    if (!isabellUpdateGltfPlayer(p,0)) goto fail;
    return p;
fail:
    isabellDestroyGltfPlayer(p); return NULL;
}
int isabellPlayGltfClip(IsabellGltfPlayer* p,int32_t clip,float speed,int loop,float fade) {
    if (!p || clip< -1 || (clip>=0 && (size_t)clip>=p->scene->clipCount) ||
        !isfinite(speed) || !isfinite(fade) || fade<0 || (fade>0 && p->fade>0)) return 0;
    PlayerClock next={clip,0,speed,loop!=0};
    if (clip>=0 && speed<0) next.time=p->scene->clips[clip].duration;
    if (fade>0) { p->next=next; p->fade=fade; p->elapsed=0; }
    else { p->current=next; p->fade=0; p->elapsed=0; }
    return 1;
}
int isabellUpdateGltfPlayer(IsabellGltfPlayer* p,float dt) {
    if (!p || !isfinite(dt) || dt<0) return 0;
    PlayerClock a=p->current,b=p->next;
    a.time+=dt*a.speed;
    if (p->fade>0) b.time+=dt*b.speed;
    if (!isfinite(a.time) || (p->fade>0 && !isfinite(b.time))) return 0;
    if (!sample(p,a,p->a,p->world,p->weightsA)) return 0;
    const IsabellGltfScene* s=p->scene;
    if (p->fade>0) {
        if (!sample(p,b,p->b,p->scratch,p->weightsB)) return 0;
        float elapsed=fminf(p->fade,p->elapsed+dt),t=elapsed/p->fade;
        isabellBlendJointPoses(p->a,p->b,t,p->blended,s->nodeCount);
        for (size_t i=0;i<p->total;i++) p->weights[i]=p->weightsA[i]+t*(p->weightsB[i]-p->weightsA[i]);
        for (size_t i=0;i<s->nodeCount;i++) {
            uint32_t node=s->order[i]; const IsabellGltfNode* n=&s->nodes[node];
            IsabellMat4 local=n->hasMatrix?n->matrix:isabellJointPoseMatrix(&p->blended[node]);
            p->world[node]=n->parent<0?local:isabellMatMultiply(p->world[n->parent],local);
        }
        p->elapsed=elapsed;
        if (t>=1) { a=b; p->fade=0; }
    } else if (p->total) memcpy(p->weights,p->weightsA,p->total*sizeof(float));
    p->current=a; p->next=b; return 1;
}
const IsabellMat4* isabellGltfPlayerWorld(const IsabellGltfPlayer* p) { return p?p->world:NULL; }
const float* isabellGltfPlayerMorphWeights(const IsabellGltfPlayer* p,uint32_t node,size_t* count) {
    if (count) *count=0;
    if (!p || node>=p->scene->nodeCount || !count) return NULL;
    *count=p->scene->nodes[node].morphWeightCount;
    return *count?p->weights+p->offset[node]:NULL;
}
int isabellGltfNodePrimitiveRange(const IsabellGltfScene* s,const IsabellGltfAsset* a,
    uint32_t node,size_t* first,size_t* count) {
    if (!s || !a || !first || !count || node>=s->nodeCount || !s->meshFirstPrimitive) return 0;
    int32_t mesh=s->nodes[node].mesh;
    if (mesh<0 || (size_t)mesh>=s->meshCount) return 0;
    size_t begin=s->meshFirstPrimitive[mesh];
    size_t end=(size_t)mesh+1<s->meshCount?s->meshFirstPrimitive[mesh+1]:a->primitiveCount;
    if (begin>end || end>a->primitiveCount) return 0;
    *first=begin; *count=end-begin; return 1;
}
static void transform(const IsabellMat4* m,const float* p,float* out) {
    for (int k=0;k<3;k++) out[k]=m->m[k]*p[0]+m->m[4+k]*p[1]+m->m[8+k]*p[2]+m->m[12+k];
}
int isabellGltfWorldBounds(const IsabellGltfPrimitive* p,const IsabellGltfVertex* vertices,
    const IsabellMat4* skin,size_t skinCount,const IsabellMat4* world,IsabellGltfBounds* bounds) {
    if (!p || !world || !bounds || !p->vertexCount || (!vertices && !p->vertices) ||
        (skin && (!skinCount || !p->joints || !p->weights)) || (!skin && skinCount)) return 0;
    if (!vertices) vertices=p->vertices;
    IsabellGltfBounds result;
    for (int k=0;k<3;k++) { result.min[k]=FLT_MAX; result.max[k]=-FLT_MAX; }
    for (uint32_t i=0;i<p->vertexCount;i++) {
        float local[3],pos[3];
        if (skin) {
            local[0]=local[1]=local[2]=0;
            for (int j=0;j<4;j++) {
                float w=p->weights[i][j]; if (!isfinite(w) || w<0) return 0;
                if (!w) continue;
                uint32_t joint=p->joints[i][j]; if (joint>=skinCount) return 0;
                float v[3]; transform(&skin[joint],vertices[i].position,v);
                for (int k=0;k<3;k++) local[k]+=w*v[k];
            }
        } else memcpy(local,vertices[i].position,sizeof(local));
        transform(world,local,pos);
        for (int k=0;k<3;k++) {
            if (!isfinite(pos[k])) return 0;
            if (pos[k]<result.min[k]) result.min[k]=pos[k];
            if (pos[k]>result.max[k]) result.max[k]=pos[k];
        }
    }
    *bounds=result; return 1;
}
