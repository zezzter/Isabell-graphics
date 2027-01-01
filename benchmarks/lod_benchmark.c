#include "isabell_visibility.h"
#include <stdio.h>
#include <time.h>
#include <stdint.h>
static double milliseconds(void) {
    struct timespec t; timespec_get(&t,TIME_UTC);
    return (double)t.tv_sec*1000.0+(double)t.tv_nsec/1000000.0;
}
int main(void) {
    static const float thresholds[]={5,10,20,40,80,160,320};
    IsabellLodTable table;
    if (!isabellPrepareLodTable(thresholds,8,0.1f,&table)) return 1;
    enum { N=2000000 };
    uint64_t a=0,b=0;
    double start=milliseconds();
    for (uint32_t i=0;i<N;i++) {
        float distance=(float)((i*2654435761u)>>20)*0.4f;
        a+=isabellSelectLod(distance,thresholds,8,i%8,0.1f);
    }
    double legacy=milliseconds()-start; start=milliseconds();
    for (uint32_t i=0;i<N;i++) {
        float distance=(float)((i*2654435761u)>>20)*0.4f;
        b+=isabellSelectPreparedLod(&table,distance,i%8);
    }
    double prepared=milliseconds()-start;
    printf("%u LOD selections: validated %.3f ms, prepared %.3f ms",N,legacy,prepared);
    if (prepared>0) printf(" (%.2fx)",legacy/prepared);
    printf("\nChecksums: %llu / %llu\n",(unsigned long long)a,(unsigned long long)b);
    return a==b?0:1;
}
