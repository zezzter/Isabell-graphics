#include "isabell_clustered.h"
#include <math.h>
#include <limits.h>
#include <stdlib.h>
size_t isabellClusterCount(IsabellClusterGrid g) {
    if (!g.x || !g.y || !g.z || g.x>1048576u/g.y || (uint64_t)g.x*g.y>1048576u/g.z ||
        !isfinite(g.nearPlane) || !isfinite(g.farPlane) || !isfinite(g.verticalFov) || !isfinite(g.aspect) ||
        g.nearPlane<=0 || g.farPlane<=g.nearPlane || g.verticalFov<=0 || g.verticalFov>=3.14159265f || g.aspect<=0)
        return 0;
    return (size_t)g.x*g.y*g.z;
}
static int intersects(const IsabellClusterLight* l,const float lo[3],const float hi[3]) {
    float r=l->positionRadius[3],dist=0;
    if (!isfinite(r) || r<=0) return 0;
    for (int i=0;i<3;i++) {
        float x=l->positionRadius[i];
        if (!isfinite(x)) return 0;
        float d=x<lo[i]?lo[i]-x:x>hi[i]?x-hi[i]:0;
        dist+=d*d;
    }
    return dist<=r*r;
}
int isabellBuildLightClustersWithScratch(IsabellClusterGrid g,const IsabellClusterLight* lights,uint32_t n,
    IsabellClusterRange* ranges,size_t capacity,uint32_t* indices,size_t indexCapacity,size_t* required,
    uint32_t* active,size_t scratchCapacity) {
    size_t count=isabellClusterCount(g);
    if (!required) return 0;
    *required=0;
    if (!count || !ranges || capacity<count || (n && !lights)) return 0;
    double ty=tan((double)g.verticalFov*0.5),tx=ty*g.aspect;
    if (!isfinite(tx) || tx>1e20) return 0;
    if (n && (!active || scratchCapacity<n)) return 0;
    size_t at=0;
    for (uint32_t z=0;z<g.z;z++) {
        double z0=g.nearPlane*pow((double)g.farPlane/g.nearPlane,(double)z/g.z);
        double z1=g.nearPlane*pow((double)g.farPlane/g.nearPlane,(double)(z+1)/g.z);
        uint32_t activeCount=0;
        for (uint32_t i=0;i<n;i++) {
            float radius=lights[i].positionRadius[3],depth=-lights[i].positionRadius[2];
            if (isfinite(radius) && radius>0 && isfinite(depth) &&
                depth+radius>=(float)z0 && depth-radius<=(float)z1) active[activeCount++]=i;
        }
        for (uint32_t y=0;y<g.y;y++) for (uint32_t x=0;x<g.x;x++) {
            double x0=2.0*x/g.x-1,x1=2.0*(x+1)/g.x-1;
            double y0=2.0*y/g.y-1,y1=2.0*(y+1)/g.y-1;
            float lo[3]={(float)fmin(x0*tx*z0,x0*tx*z1),(float)fmin(y0*ty*z0,y0*ty*z1),(float)-z1};
            float hi[3]={(float)fmax(x1*tx*z0,x1*tx*z1),(float)fmax(y1*ty*z0,y1*ty*z1),(float)-z0};
            size_t cluster=((size_t)z*g.y+y)*g.x+x,begin=at;
            for (uint32_t j=0;j<activeCount;j++) {
                uint32_t i=active[j];
                if (!intersects(&lights[i],lo,hi)) continue;
                if (at==UINT32_MAX) return 0;
                if (indices && at<indexCapacity) indices[at]=i;
                ++at;
            }
            ranges[cluster]=(IsabellClusterRange){(uint32_t)begin,(uint32_t)(at-begin)};
        }
    }
    *required=at;
    return !indices || at<=indexCapacity;
}

int isabellBuildLightClusters(IsabellClusterGrid g,const IsabellClusterLight* lights,uint32_t n,
    IsabellClusterRange* ranges,size_t capacity,uint32_t* indices,size_t indexCapacity,size_t* required) {
    if ((uint64_t)n>SIZE_MAX/sizeof(uint32_t)) return 0;
    uint32_t* scratch=n?malloc((size_t)n*sizeof(*scratch)):NULL;
    if (n && !scratch) return 0;
    int ok=isabellBuildLightClustersWithScratch(g,lights,n,ranges,capacity,indices,indexCapacity,required,scratch,n);
    free(scratch); return ok;
}
