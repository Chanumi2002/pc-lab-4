#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <omp.h>

static uint64_t mix(uint64_t z) {
    z+=UINT64_C(0x9e3779b97f4a7c15);
    z=(z^(z>>30))*UINT64_C(0xbf58476d1ce4e5b9);
    z=(z^(z>>27))*UINT64_C(0x94d049bb133111eb);
    return z^(z>>31);
}
static double uniform(uint64_t index) { return (mix(index)>>11)*0x1.0p-53; }
static long long contribution(long long i,long long n) {
    (void)n; double x=uniform(2*(uint64_t)i),y=uniform(2*(uint64_t)i+1);
    return x*x+y*y<=1.0;
}
int main(int argc, char **argv) {
    const char *mode = argc > 1 ? argv[1] : "serial";
    long long n = argc > 2 ? atoll(argv[2]) : 10000000;
    if (n < 1 || (strcmp(mode,"serial") && strcmp(mode,"race") && strcmp(mode,"critical") && strcmp(mode,"atomic"))) {
        fprintf(stderr,"Usage: %s serial|race|critical|atomic [positive_iterations]\n",argv[0]); return 1;
    }
    omp_set_dynamic(0);
    int requested = omp_get_max_threads(), actual = 1;
    long long reference = 0, sum = 0;
    for (long long i=0; i<n; ++i) reference += contribution(i,n);
    double start = omp_get_wtime();
    if (!strcmp(mode,"serial")) {
        for (long long i=0; i<n; ++i) sum += contribution(i,n);
    } else {
        #pragma omp parallel default(none) shared(sum,actual,n,mode)
        {
            #pragma omp single
            actual = omp_get_num_threads();
            #pragma omp for schedule(static)
            for (long long i=0; i<n; ++i) {
                long long value = contribution(i,n);
                if (!strcmp(mode,"critical")) {
                    #pragma omp critical(accumulate)
                    sum += value;
                } else if (!strcmp(mode,"atomic")) {
                    #pragma omp atomic update
                    sum += value;
                } else {
                    /* Deliberate Lab 3 baseline: this shared update has a data race. */
                    sum += value;
                }
            }
        }
    }
    double seconds = omp_get_wtime()-start;
    double result = 4.0*(double)sum/(double)n;
    int correct = sum==reference;
    printf("%s,%d,%d,%lld,%.9f,%.15g,%s\n",mode,requested,actual,n,seconds,result,correct?"YES":"NO");
    return strcmp(mode,"race") && !correct;
}
