#include "isabell_frame.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"Frame test failed at line %d\n",__LINE__); goto done; } } while (0)
int main(void) {
    int result=1; IsabellContext context={0}; IsabellGraphicsDevice device={0};
    IsabellFrameScheduler* scheduler=NULL; IsabellPhysicalDevice* adapters=NULL;
    uint32_t count=0;
    CHECK(isabellCreateContext(&context,"Isabell frame test")==ISABELL_SUCCESS);
    CHECK(isabellEnumerateAdapters(&context,&count,NULL)==ISABELL_SUCCESS && count);
    adapters=calloc(count,sizeof(*adapters)); CHECK(adapters);
    CHECK(isabellEnumerateAdapters(&context,&count,adapters)==ISABELL_SUCCESS);
    CHECK(isabellCreateGraphicsDevice(adapters[0],&device)==ISABELL_SUCCESS);
    CHECK(isabellCreateFrameScheduler(adapters[0],&device,3,4096,ISABELL_BUFFER_USAGE_UNIFORM_BUFFER_BIT,&scheduler)==ISABELL_SUCCESS);
    for (uint32_t i=0;i<12;i++) {
        IsabellCommandBuffer cmd; uint32_t index; IsabellFrameUpload a,b;
        CHECK(isabellBeginFrame(scheduler,UINT64_MAX,&cmd,&index)==ISABELL_SUCCESS && cmd && index==i%3);
        CHECK(isabellAllocateFrameUpload(scheduler,64,256,&a) && a.offset%256==0);
        CHECK(isabellAllocateFrameUpload(scheduler,128,256,&b) && b.offset%256==0 && b.offset>a.offset);
        CHECK(!isabellAllocateFrameUpload(scheduler,4096,1,&b));
        memset(a.mapped,0,64);
        CHECK(isabellSubmitFrame(scheduler,NULL)==ISABELL_SUCCESS);
    }
    {
        IsabellCommandBuffer cmd; uint32_t index;
        CHECK(isabellBeginFrame(scheduler,UINT64_MAX,&cmd,&index)==ISABELL_SUCCESS);
        isabellCancelFrame(scheduler);
        CHECK(isabellBeginFrame(scheduler,UINT64_MAX,&cmd,&index)==ISABELL_SUCCESS);
        isabellCancelFrame(scheduler);
    }
    puts("GPU frame scheduler test passed"); result=0;
done:
    isabellDestroyFrameScheduler(scheduler);
    isabellDestroyGraphicsDevice(&device); isabellDestroyContext(&context); free(adapters);
    return result;
}
