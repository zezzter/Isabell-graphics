#include "isabell_pipeline.h"
#include <string.h>

void isabellDestroyGraphicsPipelineResource(const IsabellGraphicsDevice* device, IsabellGraphicsPipeline* p) {
    if (!device || !device->handle || !p) return;
    if (p->pipeline) isabellDestroyPipeline(device->handle, p->pipeline, NULL);
    if (p->layout) isabellDestroyPipelineLayout(device->handle, p->layout, NULL);
    if (p->renderPass) isabellDestroyRenderPass(device->handle, p->renderPass, NULL);
    memset(p, 0, sizeof(*p));
}

IsabellResult isabellCreateGraphicsPipelineResource(const IsabellGraphicsDevice* device,
    const IsabellGraphicsPipelineDesc* desc, IsabellGraphicsPipeline* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out, 0, sizeof(*out));
    if (!device || !device->handle || !desc || !desc->vertexShader || !desc->fragmentShader ||
        (desc->blendMode < ISABELL_BLEND_OPAQUE || desc->blendMode > ISABELL_BLEND_ADDITIVE) ||
        (desc->bindingCount && !desc->bindings) || (desc->attributeCount && !desc->attributes) ||
        (desc->extraColorCount>2 || (desc->extraColorCount && (!desc->extraColorFormats || (desc->samples && desc->samples!=ISABELL_SAMPLE_COUNT_1_BIT)))) ||
        (desc->setLayoutCount && !desc->setLayouts) || (desc->pushConstantCount && !desc->pushConstants))
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellDevice d = device->handle;
    IsabellAttachmentDescription attachments[4] = {{0}};
    IsabellAttachmentDescription attachment = {0};
    attachment.format = desc->colorFormat;
    IsabellSampleCountFlagBits samples=desc->samples?desc->samples:ISABELL_SAMPLE_COUNT_1_BIT;
    if (samples!=ISABELL_SAMPLE_COUNT_1_BIT && samples!=ISABELL_SAMPLE_COUNT_2_BIT &&
        samples!=ISABELL_SAMPLE_COUNT_4_BIT && samples!=ISABELL_SAMPLE_COUNT_8_BIT &&
        samples!=ISABELL_SAMPLE_COUNT_16_BIT && samples!=ISABELL_SAMPLE_COUNT_32_BIT &&
        samples!=ISABELL_SAMPLE_COUNT_64_BIT) return ISABELL_ERROR_INITIALIZATION_FAILED;
    attachment.samples = samples;
    attachment.loadOp = ISABELL_ATTACHMENT_LOAD_OP_CLEAR;
    attachment.storeOp = ISABELL_ATTACHMENT_STORE_OP_STORE;
    attachment.stencilLoadOp = ISABELL_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachment.stencilStoreOp = ISABELL_ATTACHMENT_STORE_OP_DONT_CARE;
    attachment.initialLayout = ISABELL_IMAGE_LAYOUT_UNDEFINED;
    attachment.finalLayout = desc->finalLayout;
    uint32_t colors=1+desc->extraColorCount;
    IsabellAttachmentReference refs[3];
    for (uint32_t i=0;i<colors;i++) {
        refs[i]=(IsabellAttachmentReference){i,ISABELL_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        attachments[i]=attachment;
        if (i) attachments[i].format=desc->extraColorFormats[i-1];
    }
    IsabellSubpassDescription subpass = {0};
    subpass.pipelineBindPoint = ISABELL_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = colors; subpass.pColorAttachments = refs;
    int depth = desc->depthFormat != ISABELL_FORMAT_UNDEFINED;
    IsabellAttachmentReference depthRef = {colors, ISABELL_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    if (depth) {
        attachments[colors].format = desc->depthFormat;
        attachments[colors].samples = samples;
        attachments[colors].loadOp = ISABELL_ATTACHMENT_LOAD_OP_CLEAR;
        attachments[colors].storeOp = desc->sampledDepth ? ISABELL_ATTACHMENT_STORE_OP_STORE : ISABELL_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[colors].stencilLoadOp = ISABELL_ATTACHMENT_LOAD_OP_DONT_CARE;
        attachments[colors].stencilStoreOp = ISABELL_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[colors].initialLayout = ISABELL_IMAGE_LAYOUT_UNDEFINED;
        attachments[colors].finalLayout = desc->sampledDepth ? ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL :
            ISABELL_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        subpass.pDepthStencilAttachment = &depthRef;
    }
    int resolve=samples!=ISABELL_SAMPLE_COUNT_1_BIT;
    IsabellAttachmentReference resolveRef={(uint32_t)(colors+(depth?1:0)),ISABELL_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    if (resolve) {
        attachments[resolveRef.attachment]=attachment;
        attachments[resolveRef.attachment].samples=ISABELL_SAMPLE_COUNT_1_BIT;
        attachments[resolveRef.attachment].loadOp=ISABELL_ATTACHMENT_LOAD_OP_DONT_CARE;
        attachments[0].storeOp=ISABELL_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[0].finalLayout=ISABELL_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        subpass.pResolveAttachments=&resolveRef;
    }
    IsabellSubpassDependency dep = {0};
    dep.srcSubpass = ISABELL_SUBPASS_EXTERNAL; dep.dstSubpass = 0;
    dep.srcStageMask = ISABELL_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstStageMask = ISABELL_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstAccessMask = ISABELL_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    if (depth) {
        dep.srcStageMask |= ISABELL_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | ISABELL_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        dep.dstStageMask |= ISABELL_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | ISABELL_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        dep.dstAccessMask |= ISABELL_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | ISABELL_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    }
    IsabellSubpassDependency deps[2] = {dep, {0}};
    if (desc->finalLayout == ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
        deps[0].srcStageMask |= ISABELL_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        deps[0].srcAccessMask |= ISABELL_ACCESS_SHADER_READ_BIT;
        deps[1].srcSubpass = 0; deps[1].dstSubpass = ISABELL_SUBPASS_EXTERNAL;
        deps[1].srcStageMask = ISABELL_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        deps[1].srcAccessMask = ISABELL_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        deps[1].dstStageMask = ISABELL_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        deps[1].dstAccessMask = ISABELL_ACCESS_SHADER_READ_BIT;
    }
    if (depth && desc->sampledDepth) {
        /* Depth may be sampled after this pass even if color is presented. */
        deps[0].srcStageMask |= ISABELL_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        deps[0].srcAccessMask |= ISABELL_ACCESS_SHADER_READ_BIT;
        deps[1].srcSubpass=0; deps[1].dstSubpass=ISABELL_SUBPASS_EXTERNAL;
        deps[1].srcStageMask=ISABELL_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|ISABELL_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT|
            ISABELL_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        deps[1].srcAccessMask=ISABELL_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT|ISABELL_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        deps[1].dstStageMask=ISABELL_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        deps[1].dstAccessMask=ISABELL_ACCESS_SHADER_READ_BIT;
    }
    IsabellRenderPassCreateInfo rp = {0};
    rp.sType = ISABELL_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    rp.attachmentCount = colors+(depth?1:0)+(resolve?1:0); rp.pAttachments = attachments;
    rp.subpassCount = 1; rp.pSubpasses = &subpass;
    rp.dependencyCount = (desc->finalLayout == ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL || (depth && desc->sampledDepth)) ? 2 : 1; rp.pDependencies = deps;
    IsabellResult r = isabellCreateRenderPass(d, &rp, NULL, &out->renderPass);
    if (r != ISABELL_SUCCESS) { out->renderPass = ISABELL_NULL_HANDLE; goto fail; }
    IsabellPipelineLayoutCreateInfo layout = {0};
    layout.sType = ISABELL_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    layout.setLayoutCount = desc->setLayoutCount; layout.pSetLayouts = desc->setLayouts;
    layout.pushConstantRangeCount = desc->pushConstantCount; layout.pPushConstantRanges = desc->pushConstants;
    r = isabellCreatePipelineLayout(d, &layout, NULL, &out->layout);
    if (r != ISABELL_SUCCESS) { out->layout = ISABELL_NULL_HANDLE; goto fail; }
    IsabellPipelineShaderStageCreateInfo stages[2] = {{0}, {0}};
    stages[0].sType = stages[1].sType = ISABELL_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = ISABELL_SHADER_STAGE_VERTEX_BIT; stages[0].module = desc->vertexShader;
    stages[0].pName = desc->vertexEntry ? desc->vertexEntry : "main";
    stages[1].stage = ISABELL_SHADER_STAGE_FRAGMENT_BIT; stages[1].module = desc->fragmentShader;
    stages[1].pName = desc->fragmentEntry ? desc->fragmentEntry : "main";
    IsabellPipelineVertexInputStateCreateInfo vi = {0};
    vi.sType = ISABELL_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vi.vertexBindingDescriptionCount = desc->bindingCount; vi.pVertexBindingDescriptions = desc->bindings;
    vi.vertexAttributeDescriptionCount = desc->attributeCount; vi.pVertexAttributeDescriptions = desc->attributes;
    IsabellPipelineInputAssemblyStateCreateInfo ia = {0};
    ia.sType = ISABELL_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = ISABELL_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    IsabellPipelineViewportStateCreateInfo vp = {0};
    vp.sType = ISABELL_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1; vp.scissorCount = 1;
    IsabellPipelineRasterizationStateCreateInfo raster = {0};
    raster.sType = ISABELL_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    raster.polygonMode = ISABELL_POLYGON_MODE_FILL; raster.lineWidth = 1.0f;
    raster.cullMode = desc->cullMode; raster.frontFace = desc->frontFace;
    IsabellPipelineMultisampleStateCreateInfo ms = {0};
    ms.sType = ISABELL_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = samples;
    IsabellPipelineColorBlendAttachmentState blend = {0};
    blend.colorWriteMask = ISABELL_COLOR_COMPONENT_R_BIT | ISABELL_COLOR_COMPONENT_G_BIT |
                           ISABELL_COLOR_COMPONENT_B_BIT | ISABELL_COLOR_COMPONENT_A_BIT;
    if (desc->disableColorWrite) blend.colorWriteMask=0;
    if (desc->blendMode != ISABELL_BLEND_OPAQUE) {
        blend.blendEnable = ISABELL_TRUE;
        blend.srcColorBlendFactor = desc->blendMode == ISABELL_BLEND_PREMULTIPLIED ?
            ISABELL_BLEND_FACTOR_ONE : ISABELL_BLEND_FACTOR_SRC_ALPHA;
        blend.dstColorBlendFactor = desc->blendMode == ISABELL_BLEND_ADDITIVE ?
            ISABELL_BLEND_FACTOR_ONE : ISABELL_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blend.colorBlendOp = ISABELL_BLEND_OP_ADD;
        blend.srcAlphaBlendFactor = ISABELL_BLEND_FACTOR_ONE;
        blend.dstAlphaBlendFactor = ISABELL_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blend.alphaBlendOp = ISABELL_BLEND_OP_ADD;
    }
    IsabellPipelineColorBlendStateCreateInfo cb = {0};
    cb.sType = ISABELL_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    IsabellPipelineColorBlendAttachmentState blends[3]={blend,blend,blend};
    cb.attachmentCount = colors; cb.pAttachments = blends;
    const IsabellDynamicState states[] = {ISABELL_DYNAMIC_STATE_VIEWPORT, ISABELL_DYNAMIC_STATE_SCISSOR};
    IsabellPipelineDynamicStateCreateInfo dyn = {0};
    dyn.sType = ISABELL_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dyn.dynamicStateCount = 2; dyn.pDynamicStates = states;
    IsabellGraphicsPipelineCreateInfo info = {0};
    info.sType = ISABELL_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    info.stageCount = 2; info.pStages = stages;
    info.pVertexInputState = &vi; info.pInputAssemblyState = &ia; info.pViewportState = &vp;
    info.pRasterizationState = &raster; info.pMultisampleState = &ms;
    IsabellPipelineDepthStencilStateCreateInfo ds = {0};
    ds.sType = ISABELL_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    ds.depthTestEnable = ISABELL_TRUE;
    ds.depthWriteEnable = desc->disableDepthWrite ? ISABELL_FALSE : ISABELL_TRUE;
    ds.depthCompareOp = ISABELL_COMPARE_OP_LESS;
    if (depth) info.pDepthStencilState = &ds;
    info.pColorBlendState = &cb; info.pDynamicState = &dyn;
    info.layout = out->layout; info.renderPass = out->renderPass; info.basePipelineIndex = -1;
    r = isabellCreateGraphicsPipelines(d, desc->cache, 1, &info, NULL, &out->pipeline);
    if (r == ISABELL_SUCCESS) { out->hasDepth = depth; out->samples=samples; out->colorCount=colors; return r; }
fail:
    isabellDestroyGraphicsPipelineResource(device, out);
    return r;
}

static IsabellResult create_framebuffer(const IsabellGraphicsDevice* device,
    const IsabellGraphicsPipeline* p, IsabellImageView color, IsabellImageView depth,
    uint32_t width, uint32_t height, IsabellFramebuffer* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    *out = ISABELL_NULL_HANDLE;
    if (!device || !device->handle || !p || !p->renderPass || !color || !width || !height ||
        p->colorCount!=1 || p->samples!=ISABELL_SAMPLE_COUNT_1_BIT || (p->hasDepth && !depth) || (!p->hasDepth && depth)) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellImageView views[2] = {color, depth};
    IsabellFramebufferCreateInfo info = {0};
    info.sType = ISABELL_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    info.renderPass = p->renderPass; info.attachmentCount = p->hasDepth ? 2 : 1; info.pAttachments = views;
    info.width = width; info.height = height; info.layers = 1;
    IsabellResult r = isabellCreateFramebuffer(device->handle, &info, NULL, out);
    if (r != ISABELL_SUCCESS) *out = ISABELL_NULL_HANDLE;
    return r;
}

IsabellResult isabellCreateColorFramebuffer(const IsabellGraphicsDevice* device,
    const IsabellGraphicsPipeline* p, IsabellImageView view, uint32_t width, uint32_t height, IsabellFramebuffer* out) {
    return create_framebuffer(device, p, view, ISABELL_NULL_HANDLE, width, height, out);
}

IsabellResult isabellCreateDepthFramebuffer(const IsabellGraphicsDevice* device,
    const IsabellGraphicsPipeline* p, IsabellImageView color, IsabellImageView depth,
    uint32_t width, uint32_t height, IsabellFramebuffer* out) {
    return create_framebuffer(device, p, color, depth, width, height, out);
}

IsabellResult isabellCreateMultiColorFramebuffer(const IsabellGraphicsDevice* d,
    const IsabellGraphicsPipeline* p,const IsabellImageView* views,uint32_t count,
    uint32_t width,uint32_t height,IsabellFramebuffer* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    *out=ISABELL_NULL_HANDLE;
    if (!d || !d->handle || !p || !p->renderPass || p->samples!=ISABELL_SAMPLE_COUNT_1_BIT ||
        !views || !width || !height || count!=p->colorCount+(p->hasDepth?1:0))
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    for (uint32_t i=0;i<count;i++) if (!views[i]) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellFramebufferCreateInfo info={0};
    info.sType=ISABELL_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    info.renderPass=p->renderPass; info.attachmentCount=count; info.pAttachments=views;
    info.width=width; info.height=height; info.layers=1;
    IsabellResult r=isabellCreateFramebuffer(d->handle,&info,NULL,out);
    if (r!=ISABELL_SUCCESS) *out=ISABELL_NULL_HANDLE;
    return r;
}

void isabellDestroyColorFramebuffer(const IsabellGraphicsDevice* device, IsabellFramebuffer framebuffer) {
    if (device && device->handle && framebuffer) isabellDestroyFramebuffer(device->handle, framebuffer, NULL);
}

void isabellCmdBeginColorPass(IsabellCommandBuffer command, const IsabellGraphicsPipeline* p,
    IsabellFramebuffer framebuffer, uint32_t width, uint32_t height, const float clear[4]) {
    if (!command || !p || !p->pipeline || !framebuffer || !width || !height || !clear) return;
    IsabellClearValue values[4] = {{0}};
    memcpy(values[0].color.float32, clear, sizeof(values[0].color.float32));
    for (uint32_t i=1;i<p->colorCount;i++) memcpy(values[i].color.float32,clear,sizeof(values[i].color.float32));
    if (p->hasDepth) values[p->colorCount].depthStencil.depth = 1.0f;
    IsabellRenderPassBeginInfo begin = {0};
    begin.sType = ISABELL_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    begin.renderPass = p->renderPass; begin.framebuffer = framebuffer;
    begin.renderArea.extent.width = width; begin.renderArea.extent.height = height;
    begin.clearValueCount = p->colorCount+(p->hasDepth?1:0); begin.pClearValues = values;
    isabellCmdBeginRenderPass(command, &begin, ISABELL_SUBPASS_CONTENTS_INLINE);
    isabellCmdBindPipeline(command, ISABELL_PIPELINE_BIND_POINT_GRAPHICS, p->pipeline);
    IsabellViewport viewport = {0, 0, (float)width, (float)height, 0, 1};
    IsabellRect2D scissor = {{0, 0}, {width, height}};
    isabellCmdSetViewport(command, 0, 1, &viewport);
    isabellCmdSetScissor(command, 0, 1, &scissor);
}

void isabellCmdDrawVertices(IsabellCommandBuffer command, const IsabellGraphicsPipeline* p,
    uint32_t vertexCount, uint32_t instanceCount) {
    if (command && p && p->layout) isabellCmdDraw(command, vertexCount, instanceCount, 0, 0);
}

void isabellCmdEndColorPass(IsabellCommandBuffer command) {
    if (command) isabellCmdEndRenderPass(command);
}
