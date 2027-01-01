#include "isabell_scene.h"
#include <math.h>

IsabellMat4 isabellMatIdentity(void) {
    IsabellMat4 r = {{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}};
    return r;
}
int isabellMatInverse(const IsabellMat4* m,IsabellMat4* out) {
    if (!m || !out) return 0;
    double a[4][8];
    for (int r=0;r<4;r++) for (int c=0;c<4;c++) {
        if (!isfinite(m->m[c*4+r])) return 0;
        a[r][c]=m->m[c*4+r]; a[r][c+4]=(r==c);
    }
    for (int c=0;c<4;c++) {
        int pivot=c;
        for (int r=c+1;r<4;r++) if (fabs(a[r][c])>fabs(a[pivot][c])) pivot=r;
        if (fabs(a[pivot][c])<1e-15) return 0;
        if (pivot!=c) for (int k=0;k<8;k++) { double t=a[c][k]; a[c][k]=a[pivot][k]; a[pivot][k]=t; }
        double d=a[c][c]; for (int k=0;k<8;k++) a[c][k]/=d;
        for (int r=0;r<4;r++) if (r!=c) {
            double f=a[r][c]; for (int k=0;k<8;k++) a[r][k]-=f*a[c][k];
        }
    }
    IsabellMat4 result;
    for (int c=0;c<4;c++) for (int r=0;r<4;r++) {
        result.m[c*4+r]=(float)a[r][c+4];
        if (!isfinite(result.m[c*4+r])) return 0;
    }
    *out=result; return 1;
}
IsabellMat4 isabellMatMultiply(IsabellMat4 a, IsabellMat4 b) {
    IsabellMat4 r = {{0}};
    for (int c=0;c<4;c++) for (int row=0;row<4;row++)
        for (int k=0;k<4;k++) r.m[c*4+row] += a.m[k*4+row]*b.m[c*4+k];
    return r;
}
IsabellMat4 isabellMatRotationY(float t) {
    float c=cosf(t), s=sinf(t);
    IsabellMat4 r = {{c,0,-s,0, 0,1,0,0, s,0,c,0, 0,0,0,1}};
    return r;
}
IsabellMat4 isabellMatRotationX(float t) {
    float c=cosf(t), s=sinf(t);
    IsabellMat4 r = {{1,0,0,0, 0,c,s,0, 0,-s,c,0, 0,0,0,1}};
    return r;
}
IsabellMat4 isabellMatPerspective(float fov, float aspect, float nearP, float farP) {
    IsabellMat4 r = {{0}};
    if (!(fov>0 && fov<3.14159265f && aspect>0 && nearP>0 && farP>nearP)) return r;
    float f=1.0f/tanf(fov*0.5f);
    r.m[0]=f/aspect; r.m[5]=-f; r.m[10]=farP/(nearP-farP);
    r.m[11]=-1; r.m[14]=(farP*nearP)/(nearP-farP);
    return r;
}
static IsabellVec3 sub(IsabellVec3 a, IsabellVec3 b) {
    IsabellVec3 r={a.x-b.x,a.y-b.y,a.z-b.z}; return r;
}
static float dot(IsabellVec3 a, IsabellVec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
static IsabellVec3 cross(IsabellVec3 a, IsabellVec3 b) {
    IsabellVec3 r={a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; return r;
}
static IsabellVec3 normalize(IsabellVec3 a) {
    float len=sqrtf(dot(a,a));
    if (len>0) { a.x/=len; a.y/=len; a.z/=len; }
    return a;
}
IsabellMat4 isabellMatLookAt(IsabellVec3 eye, IsabellVec3 target, IsabellVec3 up) {
    IsabellVec3 f=normalize(sub(target,eye)), s=normalize(cross(f,up)), u=cross(s,f);
    IsabellMat4 r={{s.x,u.x,-f.x,0, s.y,u.y,-f.y,0, s.z,u.z,-f.z,0,
        -dot(s,eye),-dot(u,eye),dot(f,eye),1}};
    return r;
}
void isabellCmdBindMesh(IsabellCommandBuffer cmd, IsabellBuffer v, IsabellDeviceSize vo,
    IsabellBuffer i, IsabellDeviceSize io, IsabellIndexType type) {
    if (!cmd || !v || !i) return;
    isabellCmdBindVertexBuffers(cmd,0,1,&v,&vo);
    isabellCmdBindIndexBuffer(cmd,i,io,type);
}
void isabellCmdDrawIndexedMesh(IsabellCommandBuffer cmd, uint32_t count) {
    if (cmd && count) isabellCmdDrawIndexed(cmd,count,1,0,0,0);
}
void isabellCmdSceneConstants(IsabellCommandBuffer cmd, const IsabellGraphicsPipeline* p,
    const IsabellMat4* mvp, const IsabellMat4* model) {
    if (!cmd || !p || !p->layout || !mvp || !model) return;
    IsabellMat4 constants[2]={*mvp,*model};
    isabellCmdPushConstants(cmd,p->layout,ISABELL_SHADER_STAGE_VERTEX_BIT,0,sizeof(constants),constants);
}
