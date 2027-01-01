#include "isabell_meshopt.h"
#include "isabell_draco.h"
#include "isabell_gltf.h"
#define CGLTF_IMPLEMENTATION
#include "../third_party/cgltf/cgltf.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

static char* copy_string(const char* s) {
    if (!s) return NULL;
    size_t n=strlen(s)+1; char* p=malloc(n);
    if (p) memcpy(p,s,n);
    return p;
}
void isabellDestroyGltf(IsabellGltfAsset* a) {
    if (!a) return;
    for (size_t i=0;i<a->primitiveCount;i++) { free(a->primitives[i].vertices); free(a->primitives[i].indices);
        free(a->primitives[i].joints); free(a->primitives[i].weights);
        for (size_t j=0;j<a->primitives[i].morphTargetCount;j++) {
            IsabellGltfMorphTarget* t=&a->primitives[i].morphTargets[j];
            free(t->positions); free(t->normals); free(t->tangents);
        }
        free(a->primitives[i].morphTargets);
    }
    for (size_t i=0;i<a->imageCount;i++) { free(a->images[i].uri); free(a->images[i].mimeType); free(a->images[i].data); }
    free(a->primitives); free(a->materials); free(a->images); memset(a,0,sizeof(*a));
}
static int32_t image_index(const cgltf_data* d,const cgltf_texture_view* v) {
    return v->texture && v->texture->image?(int32_t)(v->texture->image-d->images):-1;
}
static const cgltf_accessor* attribute(const cgltf_primitive* p,cgltf_attribute_type type) {
    for (size_t i=0;i<p->attributes_count;i++)
        if (p->attributes[i].type==type && p->attributes[i].index==0) return p->attributes[i].data;
    return NULL;
}
static int unpack_attribute(const cgltf_accessor* a,size_t count,unsigned components,
    IsabellGltfVertex* v,int field) {
    if (!a) return 1;
    if (a->count!=count || cgltf_num_components(a->type)!=components ||
        count>SIZE_MAX/(components*sizeof(float))) return 0;
    float* data=malloc(count*components*sizeof(float));
    if (!data) return 0;
    int ok=cgltf_accessor_unpack_floats(a,data,count*components)==count*components;
    if (ok) for (size_t i=0;i<count;i++) {
        float* dst=field==0?v[i].position:field==1?v[i].normal:v[i].uv;
        memcpy(dst,data+i*components,components*sizeof(float));
    }
    free(data); return ok;
}
static int load_influences(IsabellGltfPrimitive* out,const cgltf_accessor* joints,const cgltf_accessor* weights) {
    if (!joints && !weights) return 1;
    size_t n=out->vertexCount;
    if (!joints || !weights || joints->count!=n || weights->count!=n ||
        cgltf_num_components(joints->type)!=4 || cgltf_num_components(weights->type)!=4 ||
        n>SIZE_MAX/(4*sizeof(float)) || n>SIZE_MAX/sizeof(*out->joints)) return 0;
    float* tmp=malloc(n*4*sizeof(float));
    out->joints=calloc(n,sizeof(*out->joints)); out->weights=calloc(n,sizeof(*out->weights));
    if (!tmp || !out->joints || !out->weights) { free(tmp); return 0; }
    if (cgltf_accessor_unpack_floats(joints,tmp,n*4)!=n*4) { free(tmp); return 0; }
    for (size_t i=0;i<n;i++) for (int k=0;k<4;k++) {
        float v=tmp[i*4+k];
        if (!isfinite(v) || v<0 || v>65535 || floorf(v)!=v) { free(tmp); return 0; }
        out->joints[i][k]=(uint32_t)v;
    }
    if (cgltf_accessor_unpack_floats(weights,tmp,n*4)!=n*4) { free(tmp); return 0; }
    for (size_t i=0;i<n;i++) {
        float sum=0;
        for (int k=0;k<4;k++) { float v=tmp[i*4+k]; if (!isfinite(v) || v<0) { free(tmp); return 0; } sum+=v; }
        if (!isfinite(sum) || sum<=1e-8f) { free(tmp); return 0; }
        for (int k=0;k<4;k++) out->weights[i][k]=tmp[i*4+k]/sum;
    }
    free(tmp); return 1;
}
static int load_morph_attribute(const cgltf_accessor* a,size_t n,float (**out)[3]) {
    if (!a) return 1;
    if (a->count!=n || a->type!=cgltf_type_vec3 || n>SIZE_MAX/(3*sizeof(float))) return 0;
    *out=malloc(n*sizeof(**out));
    if (!*out || cgltf_accessor_unpack_floats(a,**out,n*3)!=n*3) return 0;
    for (size_t i=0;i<n;i++) for (int k=0;k<3;k++) if (!isfinite((*out)[i][k])) return 0;
    return 1;
}
static int load_morphs(const cgltf_primitive* p,IsabellGltfPrimitive* out) {
    if (!p->targets_count) return 1;
    if (p->targets_count>SIZE_MAX/sizeof(*out->morphTargets)) return 0;
    out->morphTargets=calloc(p->targets_count,sizeof(*out->morphTargets));
    if (!out->morphTargets) return 0;
    out->morphTargetCount=p->targets_count;
    for (size_t i=0;i<p->targets_count;i++) {
        IsabellGltfMorphTarget* t=&out->morphTargets[i];
        for (size_t j=0;j<p->targets[i].attributes_count;j++) {
            const cgltf_attribute* a=&p->targets[i].attributes[j];
            float (**dst)[3]=NULL;
            if (a->type==cgltf_attribute_type_position) dst=&t->positions;
            else if (a->type==cgltf_attribute_type_normal) dst=&t->normals;
            else if (a->type==cgltf_attribute_type_tangent) dst=&t->tangents;
            if (dst && (*dst || !load_morph_attribute(a->data,out->vertexCount,dst))) return 0;
        }
    }
    return 1;
}
int isabellApplyGltfMorphs(const IsabellGltfPrimitive* p,const float* weights,size_t count,
    IsabellGltfVertex* vertices,size_t cap) {
    if (!p || !p->vertices || !vertices || cap<p->vertexCount || count!=p->morphTargetCount ||
        (count && (!weights || !p->morphTargets)) || vertices==p->vertices) return 0;
    for (size_t j=0;j<count;j++) if (!isfinite(weights[j])) return 0;
    memcpy(vertices,p->vertices,p->vertexCount*sizeof(*vertices));
    for (size_t j=0;j<count;j++) {
        const IsabellGltfMorphTarget* t=&p->morphTargets[j];
        if (!weights[j]) continue;
        for (size_t i=0;i<p->vertexCount;i++) for (int k=0;k<3;k++) {
            if (t->positions) vertices[i].position[k]+=weights[j]*t->positions[i][k];
            if (t->normals) vertices[i].normal[k]+=weights[j]*t->normals[i][k];
        }
    }
    for (size_t i=0;i<p->vertexCount;i++) {
        float* n=vertices[i].normal; float len=sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
        if (len>1e-12f) for (int k=0;k<3;k++) n[k]/=len;
    }
    return 1;
}
static void generate_normals(IsabellGltfPrimitive* p) {
    for (uint32_t i=0;i<p->indexCount;i+=3) {
        IsabellGltfVertex* a=&p->vertices[p->indices[i]],*b=&p->vertices[p->indices[i+1]],*c=&p->vertices[p->indices[i+2]];
        float x=b->position[0]-a->position[0],y=b->position[1]-a->position[1],z=b->position[2]-a->position[2];
        float u=c->position[0]-a->position[0],v=c->position[1]-a->position[1],w=c->position[2]-a->position[2];
        float n[3]={y*w-z*v,z*u-x*w,x*v-y*u};
        for (int k=0;k<3;k++) { a->normal[k]+=n[k]; b->normal[k]+=n[k]; c->normal[k]+=n[k]; }
    }
    for (uint32_t i=0;i<p->vertexCount;i++) {
        float* n=p->vertices[i].normal; float len=sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
        if (len>1e-12f) for (int k=0;k<3;k++) n[k]/=len;
        else n[1]=1;
    }
}
int isabellLoadGltf(const char* path,IsabellGltfAsset* out) {
    if (!out) return 0;
    memset(out,0,sizeof(*out));
    if (!path) return 0;
    cgltf_options options={0}; cgltf_data* d=NULL;
    if (cgltf_parse_file(&options,path,&d)!=cgltf_result_success) return 0;
    if (cgltf_load_buffers(&options,d,path)!=cgltf_result_success || !isabellDecodeMeshopt(d) || cgltf_validate(d)!=cgltf_result_success ||
        d->materials_count>INT32_MAX || d->images_count>INT32_MAX) goto fail;
    size_t count=0;
    for (size_t i=0;i<d->meshes_count;i++) {
        if (d->meshes[i].primitives_count>SIZE_MAX-count) goto fail;
        count+=d->meshes[i].primitives_count;
    }
    if (count>SIZE_MAX/sizeof(*out->primitives)) goto fail;
    out->primitives=calloc(count?count:1,sizeof(*out->primitives));
    out->materials=calloc(d->materials_count?d->materials_count:1,sizeof(*out->materials));
    out->images=calloc(d->images_count?d->images_count:1,sizeof(*out->images));
    if (!out->primitives || !out->materials || !out->images) goto fail;
    out->primitiveCount=count; out->materialCount=d->materials_count; out->imageCount=d->images_count;
    for (size_t i=0;i<d->images_count;i++) {
        cgltf_image* src=&d->images[i]; IsabellGltfImage* dst=&out->images[i];
        dst->uri=copy_string(src->uri); dst->mimeType=copy_string(src->mime_type);
        if ((src->uri && !dst->uri) || (src->mime_type && !dst->mimeType)) goto fail;
        if (src->buffer_view) {
            const uint8_t* bytes=cgltf_buffer_view_data(src->buffer_view);
            dst->size=src->buffer_view->size;
            if (!bytes || !dst->size || !(dst->data=malloc(dst->size))) goto fail;
            memcpy(dst->data,bytes,dst->size);
        }
    }
    for (size_t i=0;i<d->materials_count;i++) {
        cgltf_material* m=&d->materials[i]; cgltf_pbr_metallic_roughness* p=&m->pbr_metallic_roughness;
        IsabellGltfMaterial* o=&out->materials[i];
        memcpy(o->baseColor,p->base_color_factor,sizeof(o->baseColor));
        o->metallic=p->metallic_factor; o->roughness=p->roughness_factor;
        o->normalScale=m->normal_texture.texture?m->normal_texture.scale:1;
        o->occlusionStrength=m->occlusion_texture.texture?m->occlusion_texture.scale:1;
        o->baseColorImage=image_index(d,&p->base_color_texture);
        o->metalRoughImage=image_index(d,&p->metallic_roughness_texture);
        o->normalImage=image_index(d,&m->normal_texture);
        o->occlusionImage=image_index(d,&m->occlusion_texture);
        o->doubleSided=m->double_sided;
    }
    size_t n=0;
    for (size_t i=0;i<d->meshes_count;i++) for (size_t j=0;j<d->meshes[i].primitives_count;j++) {
        cgltf_primitive* p=&d->meshes[i].primitives[j]; IsabellGltfPrimitive* o=&out->primitives[n++];
        const cgltf_accessor* pos=attribute(p,cgltf_attribute_type_position);
        const cgltf_accessor* normal=attribute(p,cgltf_attribute_type_normal);
        const cgltf_accessor* uv=attribute(p,cgltf_attribute_type_texcoord);
        if (p->type!=cgltf_primitive_type_triangles || !pos ||
            !pos->count || pos->count>UINT32_MAX || pos->count>SIZE_MAX/sizeof(*o->vertices)) goto fail;
        size_t ni=p->indices?p->indices->count:pos->count;
        if (!ni || ni%3 || ni>UINT32_MAX || ni>SIZE_MAX/sizeof(*o->indices) ||
            (p->indices && p->indices->is_sparse)) goto fail;
        o->vertexCount=(uint32_t)pos->count; o->indexCount=(uint32_t)ni;
        o->material=p->material?(int32_t)(p->material-d->materials):-1;
        o->vertices=calloc(pos->count,sizeof(*o->vertices)); o->indices=malloc(ni*sizeof(*o->indices));
        if (!o->vertices || !o->indices) goto fail;
        int decoded=0,dp=0,dn=0,du=0,dj=0,dw=0;
        if (p->has_draco_mesh_compression) {
#ifdef ISABELL_HAS_DRACO
            dp=isabellDracoHas(p,cgltf_attribute_type_position);
            dn=isabellDracoHas(p,cgltf_attribute_type_normal);
            du=isabellDracoHas(p,cgltf_attribute_type_texcoord);
            dj=isabellDracoHas(p,cgltf_attribute_type_joints);
            dw=isabellDracoHas(p,cgltf_attribute_type_weights);
            if (!dp || !isabellDecodeDraco(p,o)) goto fail;
            decoded=1;
#else
            goto fail;
#endif
        }
        if ((!dp && !unpack_attribute(pos,pos->count,3,o->vertices,0)) ||
            (!dn && !unpack_attribute(normal,pos->count,3,o->vertices,1)) ||
            (!du && !unpack_attribute(uv,pos->count,2,o->vertices,2)) ||
            (!(dj && dw) && !load_influences(o,attribute(p,cgltf_attribute_type_joints),attribute(p,cgltf_attribute_type_weights))) ||
            !load_morphs(p,o)) goto fail;
        if (!decoded) for (size_t k=0;k<ni;k++) {
            size_t index=p->indices?cgltf_accessor_read_index(p->indices,k):k;
            if (index>=pos->count) goto fail;
            o->indices[k]=(uint32_t)index;
        }
        if (!normal) generate_normals(o);
    }
    cgltf_free(d); return 1;
fail:
    cgltf_free(d); isabellDestroyGltf(out); return 0;
}
