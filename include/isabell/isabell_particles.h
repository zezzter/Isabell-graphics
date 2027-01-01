#ifndef ISABELL_PARTICLES_H_
#define ISABELL_PARTICLES_H_
#include "isabell_compute.h"
#include "isabell_scene.h"
#ifdef __cplusplus
extern "C" {
#endif
/* std430, 32 bytes. Initialize both buffers to zero before first use. */
typedef struct IsabellParticle { float positionLife[4],velocity[4]; } IsabellParticle;
/* Set 0: binding 0 previous particles, binding 1 next particles. Both storage
   buffers must be distinct, sized for count. The next buffer is also read by
   the vertex shader. Call outside a render pass on a graphics+compute queue. */
typedef struct IsabellParticleStep {
    float originLifetime[4],gravitySpeed[4];
    uint32_t count,frame;
    float deltaSeconds,spread;
} IsabellParticleStep;
IsabellResult isabellCmdStepParticles(IsabellCommandBuffer cmd,const IsabellComputePipeline* pipeline,
    IsabellDescriptorSet set,IsabellBuffer output,const IsabellParticleStep* step);
/* Draw shader uses set 0 binding 0 as the current storage buffer. Push range
   is 80 bytes, vertex stage. size is the billboard half-size in world units. */
void isabellCmdDrawParticles(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* pipeline,
    IsabellDescriptorSet set,const IsabellMat4* viewProjection,float size,uint32_t count);
#ifdef __cplusplus
}
#endif
#endif
