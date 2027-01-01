#include "isabell_meshopt.h"
#include "isabell_gltf_scene.h"
#include "../third_party/cgltf/cgltf.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

static void* array(size_t n,size_t size) {
    return n && n<=SIZE_MAX/size?calloc(n,size):NULL;
}
void isabellDestroyGltfScene(IsabellGltfScene* s) {
    if (!s) return;
    if (s->nodes) for (size_t i=0;i<s->nodeCount;i++) free(s->nodes[i].morphWeights);
    if (s->skins) for (size_t i=0;i<s->skinCount;i++) {
        free(s->skins[i].joints); free(s->skins[i].inverseBind);
    }
    if (s->clips) for (size_t i=0;i<s->clipCount;i++) {
        IsabellAnimationClip* c=&s->clips[i];
        if (c->tracks) for (size_t j=0;j<c->trackCount;j++) {
            free(c->tracks[j].times); free(c->tracks[j].values);
        }
        free(c->tracks);
    }
    free(s->nodes); free(s->skins); free(s->clips); free(s->order); free(s->meshFirstPrimitive);
    memset(s,0,sizeof(*s));
}
static int finite_array(const float* p,size_t n) {
    for (size_t i=0;i<n;i++) if (!isfinite(p[i])) return 0;
    return 1;
}
static int build_order(IsabellGltfScene* s) {
    uint8_t* state=array(s->nodeCount,1);
    uint32_t* stack=array(s->nodeCount,sizeof(*stack));
    if (!state || !stack) { free(state); free(stack); return 0; }
    size_t written=0;
    for (uint32_t i=0;i<s->nodeCount;i++) {
        size_t n=0; int32_t at=(int32_t)i;
        while (at>=0 && !state[at]) {
            state[at]=1; stack[n++]=(uint32_t)at; at=s->nodes[at].parent;
        }
        if (at>=0 && state[at]==1) { free(state); free(stack); return 0; }
        while (n) { uint32_t node=stack[--n]; state[node]=2; s->order[written++]=node; }
    }
    free(state); free(stack); return written==s->nodeCount;
}
static int load_track(const cgltf_data* d,const cgltf_animation_channel* ch,IsabellAnimationTrack* out) {
    const cgltf_animation_sampler* sm=ch->sampler;
    if (!ch->target_node || !sm || !sm->input || !sm->output || sm->input->type!=cgltf_type_scalar) return 0;
    out->node=(uint32_t)(ch->target_node-d->nodes);
    size_t components=3;
    switch (ch->target_path) {
    case cgltf_animation_path_type_translation: out->path=ISABELL_TRACK_TRANSLATION; break;
    case cgltf_animation_path_type_rotation: out->path=ISABELL_TRACK_ROTATION; components=4; break;
    case cgltf_animation_path_type_scale: out->path=ISABELL_TRACK_SCALE; break;
    case cgltf_animation_path_type_weights:
        out->path=ISABELL_TRACK_WEIGHTS;
        components=ch->target_node->mesh && ch->target_node->mesh->primitives_count?
            ch->target_node->mesh->primitives[0].targets_count:0;
        break;
    default: return 0;
    }
    switch (sm->interpolation) {
    case cgltf_interpolation_type_step: out->interpolation=ISABELL_TRACK_STEP; break;
    case cgltf_interpolation_type_linear: out->interpolation=ISABELL_TRACK_LINEAR; break;
    case cgltf_interpolation_type_cubic_spline: out->interpolation=ISABELL_TRACK_CUBIC; break;
    default: return 0;
    }
    size_t n=sm->input->count, factor=out->interpolation==ISABELL_TRACK_CUBIC?3:1;
    if (!n || !components || n>SIZE_MAX/factor/components) return 0;
    if (out->path==ISABELL_TRACK_WEIGHTS) {
        if (sm->output->type!=cgltf_type_scalar || sm->output->count!=n*factor*components) return 0;
    } else if (cgltf_num_components(sm->output->type)!=components || sm->output->count!=n*factor) return 0;
    out->componentCount=components;
    size_t values=n*factor*components;
    out->times=array(n,sizeof(float)); out->values=array(values,sizeof(float)); out->keyCount=n;
    if (!out->times || !out->values ||
        cgltf_accessor_unpack_floats(sm->input,out->times,n)!=n ||
        cgltf_accessor_unpack_floats(sm->output,out->values,values)!=values ||
        !finite_array(out->times,n) || !finite_array(out->values,values)) return 0;
    for (size_t i=0;i<n;i++) if (out->times[i]<0 || (i && out->times[i]<=out->times[i-1])) return 0;
    return 1;
}
int isabellLoadGltfScene(const char* path,IsabellGltfScene* out) {
    if (!out) return 0;
    memset(out,0,sizeof(*out));
    if (!path) return 0;
    cgltf_options opt={0}; cgltf_data* d=NULL;
    if (cgltf_parse_file(&opt,path,&d)!=cgltf_result_success) return 0;
    if (cgltf_load_buffers(&opt,d,path)!=cgltf_result_success || !isabellDecodeMeshopt(d) || cgltf_validate(d)!=cgltf_result_success ||
        !d->nodes_count || d->nodes_count>INT32_MAX || d->meshes_count>INT32_MAX || d->skins_count>INT32_MAX ||
        d->animations_count>INT32_MAX) goto fail;
    out->nodeCount=d->nodes_count; out->skinCount=d->skins_count;
    out->clipCount=d->animations_count; out->meshCount=d->meshes_count;
    out->nodes=array(out->nodeCount,sizeof(*out->nodes));
    out->order=array(out->nodeCount,sizeof(*out->order));
    out->skins=array(out->skinCount,sizeof(*out->skins));
    out->clips=array(out->clipCount,sizeof(*out->clips));
    out->meshFirstPrimitive=array(out->meshCount,sizeof(*out->meshFirstPrimitive));
    if (!out->nodes || !out->order || (out->skinCount && !out->skins) ||
        (out->clipCount && !out->clips) || (out->meshCount && !out->meshFirstPrimitive)) goto fail;
    uint64_t primitive=0;
    for (size_t i=0;i<out->meshCount;i++) {
        if (primitive>UINT32_MAX || d->meshes[i].primitives_count>UINT32_MAX-primitive) goto fail;
        out->meshFirstPrimitive[i]=(uint32_t)primitive; primitive+=d->meshes[i].primitives_count;
    }
    for (size_t i=0;i<out->nodeCount;i++) {
        cgltf_node* n=&d->nodes[i]; IsabellGltfNode* o=&out->nodes[i];
        o->parent=n->parent?(int32_t)(n->parent-d->nodes):-1;
        o->mesh=n->mesh?(int32_t)(n->mesh-d->meshes):-1;
        o->skin=n->skin?(int32_t)(n->skin-d->skins):-1;
        if (n->mesh && n->mesh->primitives_count) {
            o->morphWeightCount=n->mesh->primitives[0].targets_count;
            if (o->morphWeightCount) {
                o->morphWeights=array(o->morphWeightCount,sizeof(float));
                if (!o->morphWeights) goto fail;
                const float* weights=n->weights?n->weights:n->mesh->weights;
                size_t count=n->weights?n->weights_count:n->mesh->weights_count;
                if (weights) {
                    if (count!=o->morphWeightCount || !finite_array(weights,count)) goto fail;
                    memcpy(o->morphWeights,weights,count*sizeof(float));
                }
            }
        }
        o->hasMatrix=n->has_matrix; o->matrix=isabellMatIdentity();
        o->pose.rotation[3]=1; o->pose.scale[0]=o->pose.scale[1]=o->pose.scale[2]=1;
        if (n->has_matrix) memcpy(o->matrix.m,n->matrix,sizeof(o->matrix.m));
        if (n->has_translation) memcpy(o->pose.translation,n->translation,sizeof(o->pose.translation));
        if (n->has_rotation) memcpy(o->pose.rotation,n->rotation,sizeof(o->pose.rotation));
        if (n->has_scale) memcpy(o->pose.scale,n->scale,sizeof(o->pose.scale));
        if (!finite_array(o->matrix.m,16) || !finite_array(o->pose.translation,3) ||
            !finite_array(o->pose.rotation,4) || !finite_array(o->pose.scale,3)) goto fail;
    }
    if (!build_order(out)) goto fail;
    for (size_t i=0;i<out->skinCount;i++) {
        cgltf_skin* src=&d->skins[i]; IsabellGltfSkin* dst=&out->skins[i];
        dst->jointCount=src->joints_count;
        if (!dst->jointCount || dst->jointCount>SIZE_MAX/16) goto fail;
        dst->joints=array(dst->jointCount,sizeof(*dst->joints));
        dst->inverseBind=array(dst->jointCount,sizeof(*dst->inverseBind));
        if (!dst->joints || !dst->inverseBind) goto fail;
        for (size_t j=0;j<dst->jointCount;j++) {
            dst->joints[j]=(uint32_t)(src->joints[j]-d->nodes);
            dst->inverseBind[j]=isabellMatIdentity();
        }
        if (src->inverse_bind_matrices) {
            if (src->inverse_bind_matrices->type!=cgltf_type_mat4 ||
                src->inverse_bind_matrices->count<dst->jointCount) goto fail;
            float* tmp=array(dst->jointCount*16,sizeof(float));
            if (!tmp) goto fail;
            size_t got=cgltf_accessor_unpack_floats(src->inverse_bind_matrices,tmp,dst->jointCount*16);
            if (got!=dst->jointCount*16 || !finite_array(tmp,got)) { free(tmp); goto fail; }
            for (size_t j=0;j<dst->jointCount;j++) memcpy(dst->inverseBind[j].m,tmp+j*16,16*sizeof(float));
            free(tmp);
        }
    }
    for (size_t i=0;i<out->clipCount;i++) {
        cgltf_animation* src=&d->animations[i]; IsabellAnimationClip* dst=&out->clips[i];
        dst->tracks=array(src->channels_count,sizeof(*dst->tracks));
        if (src->channels_count && !dst->tracks) goto fail;
        for (size_t j=0;j<src->channels_count;j++) {
            cgltf_animation_channel* ch=&src->channels[j];
            if (!ch->target_node || (ch->target_node->has_matrix &&
                ch->target_path!=cgltf_animation_path_type_weights)) goto fail;
            IsabellAnimationTrack* track=&dst->tracks[dst->trackCount++];
            if (!load_track(d,ch,track)) goto fail;
            float end=track->times[track->keyCount-1]; if (end>dst->duration) dst->duration=end;
        }
    }
    cgltf_free(d); return 1;
fail:
    cgltf_free(d); isabellDestroyGltfScene(out); return 0;
}

static void normalize_quat(float* q) {
    float n=sqrtf(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]);
    if (n>1e-8f && isfinite(n)) for (int i=0;i<4;i++) q[i]/=n;
    else { q[0]=q[1]=q[2]=0; q[3]=1; }
}
static void sample_track(const IsabellAnimationTrack* t,float time,IsabellJointPose* pose) {
    size_t n=t->keyCount,lo=0,hi=n-1;
    unsigned c=t->path==ISABELL_TRACK_ROTATION?4:3;
    if (time<=t->times[0]) hi=0;
    else if (time>=t->times[n-1]) lo=hi;
    else while (hi-lo>1) { size_t mid=lo+(hi-lo)/2; if (t->times[mid]<=time) lo=mid; else hi=mid; }
    float* dst=t->path==ISABELL_TRACK_TRANSLATION?pose->translation:
        t->path==ISABELL_TRACK_SCALE?pose->scale:pose->rotation;
    size_t stride=t->interpolation==ISABELL_TRACK_CUBIC?3*c:c;
    size_t valueOffset=t->interpolation==ISABELL_TRACK_CUBIC?c:0;
    const float* a=t->values+lo*stride+valueOffset;
    const float* b=t->values+hi*stride+valueOffset;
    if (lo==hi || t->interpolation==ISABELL_TRACK_STEP) memcpy(dst,a,c*sizeof(float));
    else {
        float dt=t->times[hi]-t->times[lo],u=(time-t->times[lo])/dt;
        if (t->interpolation==ISABELL_TRACK_CUBIC) {
            float u2=u*u,u3=u2*u;
            const float* outTan=a+c; const float* inTan=b-c;
            for (unsigned k=0;k<c;k++)
                dst[k]=(2*u3-3*u2+1)*a[k]+(u3-2*u2+u)*dt*outTan[k]+
                    (-2*u3+3*u2)*b[k]+(u3-u2)*dt*inTan[k];
        } else if (c==4) {
            float dot=0; for (int k=0;k<4;k++) dot+=a[k]*b[k];
            float sign=dot<0?-1.0f:1.0f; dot=fminf(1.0f,fabsf(dot));
            float wa=1-u,wb=u;
            if (dot<0.9995f) {
                float angle=acosf(dot),denom=sinf(angle);
                wa=sinf((1-u)*angle)/denom; wb=sinf(u*angle)/denom;
            }
            for (int k=0;k<4;k++) dst[k]=wa*a[k]+sign*wb*b[k];
        } else for (unsigned k=0;k<c;k++) dst[k]=a[k]+u*(b[k]-a[k]);
    }
    if (c==4) normalize_quat(dst);
}
int isabellEvaluateGltfScene(const IsabellGltfScene* s,int32_t clip,float time,int loop,
    IsabellJointPose* poses,IsabellMat4* world,size_t cap) {
    if (!s || !s->nodes || !s->order || !poses || !world || cap<s->nodeCount || !isfinite(time) ||
        clip < -1 || (clip>=0 && (size_t)clip>=s->clipCount)) return 0;
    for (size_t i=0;i<s->nodeCount;i++) poses[i]=s->nodes[i].pose;
    if (clip>=0) {
        const IsabellAnimationClip* c=&s->clips[clip];
        if (loop && c->duration>0) { time=fmodf(time,c->duration); if (time<0) time+=c->duration; }
        for (size_t i=0;i<c->trackCount;i++) {
            const IsabellAnimationTrack* t=&c->tracks[i];
            if (t->node>=s->nodeCount || !t->keyCount) return 0;
            if (t->path!=ISABELL_TRACK_WEIGHTS) sample_track(t,time,&poses[t->node]);
        }
    }
    for (size_t i=0;i<s->nodeCount;i++) {
        uint32_t node=s->order[i]; const IsabellGltfNode* n=&s->nodes[node];
        IsabellMat4 local=n->hasMatrix?n->matrix:isabellJointPoseMatrix(&poses[node]);
        world[node]=n->parent<0?local:isabellMatMultiply(world[n->parent],local);
    }
    return 1;
}
int isabellEvaluateGltfMorphWeights(const IsabellGltfScene* s,int32_t clip,float time,
    int loop,uint32_t node,float* weights,size_t cap) {
    if (!s || node>=s->nodeCount || !weights || !isfinite(time) || clip < -1 ||
        (clip>=0 && (size_t)clip>=s->clipCount)) return 0;
    const IsabellGltfNode* n=&s->nodes[node]; size_t c=n->morphWeightCount;
    if (!c || cap<c || !n->morphWeights) return 0;
    memcpy(weights,n->morphWeights,c*sizeof(float));
    if (clip<0) return 1;
    const IsabellAnimationClip* anim=&s->clips[clip];
    if (loop && anim->duration>0) { time=fmodf(time,anim->duration); if (time<0) time+=anim->duration; }
    for (size_t i=0;i<anim->trackCount;i++) {
        const IsabellAnimationTrack* t=&anim->tracks[i];
        if (t->node!=node || t->path!=ISABELL_TRACK_WEIGHTS) continue;
        if (!t->keyCount || t->componentCount!=c) return 0;
        size_t lo=0,hi=t->keyCount-1;
        if (time<=t->times[0]) hi=0;
        else if (time>=t->times[hi]) lo=hi;
        else while (hi-lo>1) { size_t mid=lo+(hi-lo)/2; if (t->times[mid]<=time) lo=mid; else hi=mid; }
        size_t stride=t->interpolation==ISABELL_TRACK_CUBIC?3*c:c;
        size_t offset=t->interpolation==ISABELL_TRACK_CUBIC?c:0;
        const float* a=t->values+lo*stride+offset;
        const float* b=t->values+hi*stride+offset;
        if (lo==hi || t->interpolation==ISABELL_TRACK_STEP) memcpy(weights,a,c*sizeof(float));
        else {
            float dt=t->times[hi]-t->times[lo],u=(time-t->times[lo])/dt,u2=u*u,u3=u2*u;
            for (size_t k=0;k<c;k++) {
                if (t->interpolation==ISABELL_TRACK_CUBIC)
                    weights[k]=(2*u3-3*u2+1)*a[k]+(u3-2*u2+u)*dt*a[c+k]+
                        (-2*u3+3*u2)*b[k]+(u3-u2)*dt*b[-(ptrdiff_t)c+(ptrdiff_t)k];
                else weights[k]=a[k]+u*(b[k]-a[k]);
            }
        }
    }
    return 1;
}
int isabellBuildGltfSkinMatrices(const IsabellGltfScene* s,uint32_t node,const IsabellMat4* world,
    IsabellMat4* matrices,size_t cap) {
    if (!s || !world || !matrices || node>=s->nodeCount) return 0;
    int32_t skin=s->nodes[node].skin;
    if (skin<0 || (size_t)skin>=s->skinCount) return 0;
    const IsabellGltfSkin* k=&s->skins[skin]; IsabellMat4 inv;
    if (cap<k->jointCount || !isabellMatInverse(&world[node],&inv)) return 0;
    for (size_t i=0;i<k->jointCount;i++) {
        if (k->joints[i]>=s->nodeCount) return 0;
        matrices[i]=isabellMatMultiply(isabellMatMultiply(inv,world[k->joints[i]]),k->inverseBind[i]);
    }
    return 1;
}
