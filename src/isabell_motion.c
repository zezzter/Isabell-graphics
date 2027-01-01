#include "isabell_motion.h"
void isabellCmdMotionConstants(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* p,
    const IsabellMat4* current,const IsabellMat4* previous) {
    if (!cmd || !p || !p->layout || !current || !previous) return;
    IsabellMat4 matrices[2]={*current,*previous};
    isabellCmdPushConstants(cmd,p->layout,ISABELL_SHADER_STAGE_VERTEX_BIT,0,sizeof(matrices),matrices);
}
IsabellResult isabellCreateMotionTarget(IsabellPhysicalDevice p,const IsabellGraphicsDevice* d,
    const IsabellGraphicsPipeline* pipeline,uint32_t w,uint32_t h,IsabellRenderTarget* out) {
    return isabellCreateRenderTarget(p,d,pipeline,w,h,ISABELL_FORMAT_R16G16_SFLOAT,ISABELL_FORMAT_D32_SFLOAT,out);
}
