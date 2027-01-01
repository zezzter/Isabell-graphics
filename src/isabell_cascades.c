#include "isabell_cascades.h"
#include <math.h>
#include <string.h>

static IsabellVec3 add(IsabellVec3 a,IsabellVec3 b) { return (IsabellVec3){a.x+b.x,a.y+b.y,a.z+b.z}; }
static IsabellVec3 sub(IsabellVec3 a,IsabellVec3 b) { return (IsabellVec3){a.x-b.x,a.y-b.y,a.z-b.z}; }
static IsabellVec3 scale(IsabellVec3 a,float s) { return (IsabellVec3){a.x*s,a.y*s,a.z*s}; }
static float length(IsabellVec3 a) { return sqrtf(a.x*a.x+a.y*a.y+a.z*a.z); }
static int inverse(const IsabellMat4* m,IsabellMat4* out) {
    double a[4][8];
    for (int r=0;r<4;r++) for (int c=0;c<8;c++) a[r][c]=c<4?m->m[c*4+r]:(c-4==r?1:0);
    for (int c=0;c<4;c++) {
        int p=c;
        for (int r=c+1;r<4;r++) if (fabs(a[r][c])>fabs(a[p][c])) p=r;
        if (!(fabs(a[p][c])>1e-12)) return 0;
        if (p!=c) for (int j=0;j<8;j++) { double t=a[c][j]; a[c][j]=a[p][j]; a[p][j]=t; }
        double d=a[c][c]; for (int j=0;j<8;j++) a[c][j]/=d;
        for (int r=0;r<4;r++) if (r!=c) {
            double f=a[r][c]; for (int j=0;j<8;j++) a[r][j]-=f*a[c][j];
        }
    }
    for (int r=0;r<4;r++) for (int c=0;c<4;c++) out->m[c*4+r]=(float)a[r][c+4];
    return 1;
}
static int transform(const IsabellMat4* m,float x,float y,float z,IsabellVec3* out) {
    float w=m->m[3]*x+m->m[7]*y+m->m[11]*z+m->m[15];
    if (!(fabsf(w)>1e-8f)) return 0;
    out->x=(m->m[0]*x+m->m[4]*y+m->m[8]*z+m->m[12])/w;
    out->y=(m->m[1]*x+m->m[5]*y+m->m[9]*z+m->m[13])/w;
    out->z=(m->m[2]*x+m->m[6]*y+m->m[10]*z+m->m[14])/w;
    return isfinite(out->x) && isfinite(out->y) && isfinite(out->z);
}
int isabellBuildCascades(const IsabellMat4* vp,float nearD,float farD,IsabellVec3 dir,
    uint32_t resolution,float lambda,float padding,IsabellCascade out[ISABELL_CASCADE_COUNT]) {
    if (!vp || !out || !(nearD>0 && farD>nearD && lambda>=0 && lambda<=1 && padding>=0) ||
        !resolution || !isfinite(farD) || !isfinite(padding)) return 0;
    float len=length(dir);
    if (!(len>0) || !isfinite(len)) return 0;
    dir=scale(dir,1/len);
    IsabellMat4 inv;
    if (!inverse(vp,&inv)) return 0;
    IsabellVec3 nearCorners[4],farCorners[4];
    for (int i=0;i<4;i++) {
        float x=(i&1)?1:-1,y=(i&2)?1:-1;
        if (!transform(&inv,x,y,0,&nearCorners[i]) || !transform(&inv,x,y,1,&farCorners[i])) return 0;
    }
    IsabellCascade result[ISABELL_CASCADE_COUNT];
    float previous=nearD, previousStart=nearD;
    for (int c=0;c<ISABELL_CASCADE_COUNT;c++) {
        float t=(float)(c+1)/ISABELL_CASCADE_COUNT;
        float split=lambda*nearD*powf(farD/nearD,t)+(1-lambda)*(nearD+(farD-nearD)*t);
        if (c==ISABELL_CASCADE_COUNT-1) split=farD;
        /* Include the previous cascade's blend region in this projection. */
        float fitStart=c?previous-0.1f*(previous-previousStart):previous;
        float a=(fitStart-nearD)/(farD-nearD),b=(split-nearD)/(farD-nearD);
        IsabellVec3 corners[8],center={0};
        for (int i=0;i<4;i++) {
            IsabellVec3 ray=sub(farCorners[i],nearCorners[i]);
            corners[i]=add(nearCorners[i],scale(ray,a)); corners[i+4]=add(nearCorners[i],scale(ray,b));
        }
        for (int i=0;i<8;i++) center=add(center,scale(corners[i],0.125f));
        float radius=0;
        for (int i=0;i<8;i++) { float d=length(sub(corners[i],center)); if (d>radius) radius=d; }
        radius=ceilf(radius*16)/16;
        if (!(radius>0) || !isfinite(radius)) return 0;
        /* Leave one texel of room for the snapped projection. */
        radius*=1.0f+2.0f/(float)resolution;
        float texel=2*radius/(float)resolution;
        IsabellVec3 eye=add(center,scale(dir,radius+padding+1));
        IsabellVec3 up=fabsf(dir.y)>0.95f?(IsabellVec3){1,0,0}:(IsabellVec3){0,1,0};
        IsabellMat4 view=isabellMatLookAt(eye,center,up);
        view.m[12]=roundf(view.m[12]/texel)*texel;
        view.m[13]=roundf(view.m[13]/texel)*texel;
        float minZ=INFINITY,maxZ=-INFINITY;
        for (int i=0;i<8;i++) {
            IsabellVec3 p;
            if (!transform(&view,corners[i].x,corners[i].y,corners[i].z,&p)) return 0;
            if (p.z<minZ) minZ=p.z;
            if (p.z>maxZ) maxZ=p.z;
        }
        float n=-maxZ-padding,f=-minZ+padding;
        if (!(f>n)) return 0;
        IsabellMat4 proj={{0}};
        proj.m[0]=1/radius; proj.m[5]=-1/radius; proj.m[10]=1/(n-f);
        proj.m[14]=n/(n-f); proj.m[15]=1;
        result[c].lightViewProjection=isabellMatMultiply(proj,view);
        result[c].nearDistance=previous; result[c].farDistance=split;
        previousStart=previous; previous=split;
    }
    memcpy(out,result,sizeof(result)); return 1;
}
