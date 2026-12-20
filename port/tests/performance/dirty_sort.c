#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <time.h>
static int cmp_u32(const void *x,const void *y) {
    uint32_t a=*(const uint32_t *)x,b=*(const uint32_t *)y;
    return (a>b)-(a<b);
}
#include "../../src/gs/dirty_sort.h"
static uint32_t a[8192],b[8192],src[8192];
static volatile uint32_t sum;
int main(void){
    unsigned seed=42;
    unsigned sizes[]={0,1,63,64,65,128,512,1024,4096,4097,8192};
    for(unsigned k=0;k<sizeof(sizes)/sizeof(*sizes);++k){
        unsigned n=sizes[k];
        for(int pass=0;pass<60;pass++){
            unsigned cap=pass%3==0?65536:pass%3==1?120000:10240;
            for(unsigned j=0;j<n;j++)src[j]=(seed=seed*1664525u+1013904223u)%cap;
            memcpy(a,src,4*n);memcpy(b,src,4*n);
            qsort(a,n,4,cmp_u32);dirty_sort(b,n,cap);
            assert(!memcmp(a,b,n*4));
        }
        if(n!=128 && n!=1024 && n!=4096)continue;
        int reps=4000000/n;
        for(int test=0;test<2;test++){
            clock_t t=clock();
            for(int j=0;j<reps;j++){
                memcpy(b,src,4*n);
                if(test)dirty_sort(b,n,10240);else qsort(b,n,4,cmp_u32);
                sum+=b[j%n];
            }
            printf("%s n=%u %.3f us per sort\n",test?"rearm":"qsort",n,1e6*(clock()-t)/CLOCKS_PER_SEC/reps);
        }
    }
    puts("PASS identical ordering, 660 cases");
}
