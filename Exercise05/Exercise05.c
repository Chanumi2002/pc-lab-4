#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <omp.h>

int main(int argc,char **argv) {
    const char *mode=argc>1?argv[1]:"A";
    if(strcmp(mode,"A") && strcmp(mode,"B") && strcmp(mode,"C")) return 1;
    omp_set_dynamic(0);
    const int n=100000;
    for(int run=1;run<=10;++run) {
        long long sum=0,visits=0,inits=0,merges=0;
        int actual=1;
        double start=omp_get_wtime();
        if(!strcmp(mode,"A")) {
            #pragma omp parallel shared(sum,actual) reduction(+:visits)
            {
                #pragma omp single
                actual=omp_get_num_threads();
                #pragma omp for
                for(int r=1;r<=n;++r) {
                    #pragma omp atomic update
                    sum=sum+r;
                    ++visits;
                }
            }
        } else if(!strcmp(mode,"B")) {
            #pragma omp parallel shared(sum,actual) reduction(+:visits,inits,merges)
            {
                long long local_sum=0;
                ++inits;
                #pragma omp single
                actual=omp_get_num_threads();
                #pragma omp for
                for(int r=1;r<=n;++r) { local_sum+=r; ++visits; }
                #pragma omp atomic update
                sum+=local_sum;
                ++merges;
            }
        } else {
            #pragma omp parallel shared(actual) reduction(+:sum,visits)
            {
                #pragma omp single
                actual=omp_get_num_threads();
                #pragma omp for
                for(int r=1;r<=n;++r) { sum+=r; ++visits; }
            }
        }
        double seconds=omp_get_wtime()-start;
        printf("%s,%d,%d,%d,%.9f,%lld,%lld,%lld,%lld,%s\n",mode,omp_get_max_threads(),actual,run,seconds,sum,inits,visits,merges,sum==5000050000LL && visits==100000?"YES":"NO");
        if(sum!=5000050000LL || visits!=100000) return 2;
    }
    return 0;
}
