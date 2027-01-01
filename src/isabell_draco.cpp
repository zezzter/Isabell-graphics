#include "isabell_draco.h"
#include <draco/compression/decode.h>
#include <draco/mesh/mesh.h>
#include <cmath>
#include <cstdlib>
#include <limits>

static const cgltf_attribute* find_attribute(const cgltf_primitive* p,cgltf_attribute_type type) {
    for (cgltf_size i=0;i<p->draco_mesh_compression.attributes_count;i++) {
        const cgltf_attribute* a=&p->draco_mesh_compression.attributes[i];
        if (a->type==type && a->index==0) return a;
    }
    return nullptr;
}
int isabellDracoHas(const cgltf_primitive* p,cgltf_attribute_type type) {
    return p && p->has_draco_mesh_compression && find_attribute(p,type)!=nullptr;
}
int isabellDecodeDraco(const cgltf_primitive* p,IsabellGltfPrimitive* out) {
    if (!p || !out || !p->has_draco_mesh_compression) return 0;
    const cgltf_buffer_view* view=p->draco_mesh_compression.buffer_view;
    const uint8_t* bytes=view?cgltf_buffer_view_data(view):nullptr;
    if (!bytes || !view->size) return 0;
    draco::DecoderBuffer buffer;
    buffer.Init(reinterpret_cast<const char*>(bytes),view->size);
    draco::Decoder decoder;
    auto result=decoder.DecodeMeshFromBuffer(&buffer);
    if (!result.ok()) return 0;
    auto mesh=std::move(result).value();
    if (!mesh || mesh->num_points()!=out->vertexCount ||
        static_cast<uint64_t>(mesh->num_faces())*3!=out->indexCount) return 0;
    for (uint32_t i=0;i<mesh->num_faces();i++) {
        const auto& face=mesh->face(draco::FaceIndex(i));
        for (int k=0;k<3;k++) {
            uint32_t v=face[k].value();
            if (v>=out->vertexCount) return 0;
            out->indices[i*3+k]=v;
        }
    }
    bool joints=isabellDracoHas(p,cgltf_attribute_type_joints)!=0;
    bool weights=isabellDracoHas(p,cgltf_attribute_type_weights)!=0;
    if (joints!=weights) return 0;
    if (joints) {
        out->joints=static_cast<uint32_t (*)[4]>(std::calloc(out->vertexCount,sizeof(*out->joints)));
        out->weights=static_cast<float (*)[4]>(std::calloc(out->vertexCount,sizeof(*out->weights)));
        if (!out->joints || !out->weights) return 0;
    }
    const cgltf_attribute_type types[]={cgltf_attribute_type_position,cgltf_attribute_type_normal,
        cgltf_attribute_type_texcoord,cgltf_attribute_type_joints,cgltf_attribute_type_weights};
    for (auto type:types) {
        const cgltf_attribute* a=find_attribute(p,type);
        if (!a) continue;
        if (a->draco_id>UINT32_MAX) return 0;
        const draco::PointAttribute* attr=mesh->GetAttributeByUniqueId(static_cast<uint32_t>(a->draco_id));
        int components=type==cgltf_attribute_type_texcoord?2:
            (type==cgltf_attribute_type_joints || type==cgltf_attribute_type_weights)?4:3;
        if (!attr || attr->num_components()!=components) return 0;
        for (uint32_t i=0;i<out->vertexCount;i++) {
            float v[4]={};
            if (!attr->ConvertValue<float>(attr->mapped_index(draco::PointIndex(i)),components,v)) return 0;
            for (int k=0;k<components;k++) if (!std::isfinite(v[k])) return 0;
            if (type==cgltf_attribute_type_position) for (int k=0;k<3;k++) out->vertices[i].position[k]=v[k];
            else if (type==cgltf_attribute_type_normal) for (int k=0;k<3;k++) out->vertices[i].normal[k]=v[k];
            else if (type==cgltf_attribute_type_texcoord) for (int k=0;k<2;k++) out->vertices[i].uv[k]=v[k];
            else if (type==cgltf_attribute_type_joints) for (int k=0;k<4;k++) {
                if (v[k]<0 || v[k]>65535 || std::floor(v[k])!=v[k]) return 0;
                out->joints[i][k]=static_cast<uint32_t>(v[k]);
            } else {
                float sum=0;
                for (int k=0;k<4;k++) { if (v[k]<0) return 0; sum+=v[k]; }
                if (!std::isfinite(sum) || sum<=1e-8f) return 0;
                for (int k=0;k<4;k++) out->weights[i][k]=v[k]/sum;
            }
        }
    }
    return 1;
}
