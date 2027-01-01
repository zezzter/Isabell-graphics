#ifndef ISABELL_PIPELINE_H_
#define ISABELL_PIPELINE_H_
#include "isabell_runtime.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum IsabellBlendMode {
    ISABELL_BLEND_OPAQUE = 0,
    ISABELL_BLEND_ALPHA,
    ISABELL_BLEND_PREMULTIPLIED,
    ISABELL_BLEND_ADDITIVE
} IsabellBlendMode;

/* Triangle-list pipeline with dynamic viewport/scissor. */
typedef struct IsabellGraphicsPipelineDesc {
    IsabellShaderModule vertexShader;
    IsabellShaderModule fragmentShader;
    const char* vertexEntry;
    const char* fragmentEntry;
    IsabellFormat colorFormat;
    /* UNDEFINED disables depth testing. */
    IsabellFormat depthFormat;
    IsabellImageLayout finalLayout;
    uint32_t bindingCount;
    const IsabellVertexInputBindingDescription* bindings;
    uint32_t attributeCount;
    const IsabellVertexInputAttributeDescription* attributes;
    uint32_t setLayoutCount;
    const IsabellDescriptorSetLayout* setLayouts;
    uint32_t pushConstantCount;
    const IsabellPushConstantRange* pushConstants;
    IsabellCullModeFlags cullMode;
    IsabellFrontFace frontFace;
    /* Zero preserves opaque rendering and depth writes. */
    IsabellBlendMode blendMode;
    int disableDepthWrite;
    int disableColorWrite;
    /* Optional reusable pipeline cache. */
    IsabellPipelineCache cache;
    /* Zero or 1 means single sample. Larger counts require a resolve attachment. */
    IsabellSampleCountFlagBits samples;
    /* Optional additional color attachments, up to two. Single-sample only. */
    uint32_t extraColorCount;
    const IsabellFormat* extraColorFormats;
    /* Store depth for later sampling. Requires a sampled depth image. */
    int sampledDepth;
} IsabellGraphicsPipelineDesc;

typedef struct IsabellGraphicsPipeline {
    IsabellRenderPass renderPass;
    IsabellPipelineLayout layout;
    IsabellPipeline pipeline;
    int hasDepth;
    IsabellSampleCountFlagBits samples;
    uint32_t colorCount;
} IsabellGraphicsPipeline;

/* Shader modules may be released after successful pipeline creation. */
IsabellResult isabellCreateGraphicsPipelineResource(const IsabellGraphicsDevice* device,
    const IsabellGraphicsPipelineDesc* desc, IsabellGraphicsPipeline* out);
/* Ensure GPU work using these objects has completed before destroying them. */
void isabellDestroyGraphicsPipelineResource(const IsabellGraphicsDevice* device, IsabellGraphicsPipeline* pipeline);
IsabellResult isabellCreateColorFramebuffer(const IsabellGraphicsDevice* device,
    const IsabellGraphicsPipeline* pipeline, IsabellImageView colorView,
    uint32_t width, uint32_t height, IsabellFramebuffer* out);
IsabellResult isabellCreateDepthFramebuffer(const IsabellGraphicsDevice* device,
    const IsabellGraphicsPipeline* pipeline, IsabellImageView colorView, IsabellImageView depthView,
    uint32_t width, uint32_t height, IsabellFramebuffer* out);
/* Views are ordered color attachments first, then depth if present. */
IsabellResult isabellCreateMultiColorFramebuffer(const IsabellGraphicsDevice* device,
    const IsabellGraphicsPipeline* pipeline,const IsabellImageView* views,uint32_t count,
    uint32_t width,uint32_t height,IsabellFramebuffer* out);
void isabellDestroyColorFramebuffer(const IsabellGraphicsDevice* device, IsabellFramebuffer framebuffer);

/* Record inside an already begun command buffer. */
void isabellCmdBeginColorPass(IsabellCommandBuffer command, const IsabellGraphicsPipeline* pipeline,
    IsabellFramebuffer framebuffer, uint32_t width, uint32_t height, const float clear[4]);
void isabellCmdDrawVertices(IsabellCommandBuffer command, const IsabellGraphicsPipeline* pipeline,
    uint32_t vertexCount, uint32_t instanceCount);
void isabellCmdEndColorPass(IsabellCommandBuffer command);

#ifdef __cplusplus
}
#endif
#endif
