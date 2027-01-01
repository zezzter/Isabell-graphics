#include "isabell_meshopt.h"
#include "../third_party/meshoptimizer/meshoptimizer.h"
#include <cstdlib>
#include <cstdint>
#include <limits>

int isabellDecodeMeshopt(cgltf_data* data) {
    if (!data) return 0;
    for (cgltf_size i=0;i<data->buffer_views_count;i++) {
        cgltf_buffer_view& view=data->buffer_views[i];
        if (!view.has_meshopt_compression) continue;
        const cgltf_meshopt_compression& m=view.meshopt_compression;
        if (!m.buffer || !m.buffer->data || !m.count || !m.stride ||
            m.offset>m.buffer->size || m.size>m.buffer->size-m.offset ||
            m.count>std::numeric_limits<size_t>::max()/m.stride ||
            m.count*m.stride!=view.size || view.data) return 0;
        if (m.mode==cgltf_meshopt_compression_mode_attributes &&
            (m.stride%4 || m.stride>256)) return 0;
        if ((m.mode==cgltf_meshopt_compression_mode_triangles ||
             m.mode==cgltf_meshopt_compression_mode_indices) &&
            ((m.stride!=2 && m.stride!=4) || m.filter!=cgltf_meshopt_compression_filter_none)) return 0;
        if (m.mode==cgltf_meshopt_compression_mode_triangles && m.count%3) return 0;
        if (m.filter==cgltf_meshopt_compression_filter_octahedral && m.stride!=4 && m.stride!=8) return 0;
        if (m.filter==cgltf_meshopt_compression_filter_quaternion && m.stride!=8) return 0;
        if (m.filter==cgltf_meshopt_compression_filter_exponential && m.stride%4) return 0;
        void* dst=std::malloc(view.size);
        if (!dst) return 0;
        const unsigned char* src=static_cast<const unsigned char*>(m.buffer->data)+m.offset;
        int result=-1;
        switch (m.mode) {
        case cgltf_meshopt_compression_mode_attributes: result=meshopt_decodeVertexBuffer(dst,m.count,m.stride,src,m.size); break;
        case cgltf_meshopt_compression_mode_triangles: result=meshopt_decodeIndexBuffer(dst,m.count,m.stride,src,m.size); break;
        case cgltf_meshopt_compression_mode_indices: result=meshopt_decodeIndexSequence(dst,m.count,m.stride,src,m.size); break;
        default: break;
        }
        if (result) { std::free(dst); return 0; }
        switch (m.filter) {
        case cgltf_meshopt_compression_filter_none: break;
        case cgltf_meshopt_compression_filter_octahedral: meshopt_decodeFilterOct(dst,m.count,m.stride); break;
        case cgltf_meshopt_compression_filter_quaternion: meshopt_decodeFilterQuat(dst,m.count,m.stride); break;
        case cgltf_meshopt_compression_filter_exponential: meshopt_decodeFilterExp(dst,m.count,m.stride); break;
        default: std::free(dst); return 0;
        }
        view.data=dst; /* cgltf_free owns the decoded allocation. */
    }
    return 1;
}
