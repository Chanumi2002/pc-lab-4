#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <omp.h>

static double contribution(long long i,long long n) {
    (void)n; double k=(double)(i+1);
    /* The x in the question denotes multiplication: sqrt(2*(i+1)). */
    return k-k*k+sqrt(2.0*(k+1.0));
}
int main(int argc, char **argv) {
    const char *mode = argc > 1 ? argv[1] : "serial";
    long long n = argc > 2 ? atoll(argv[2]) : 10000000;
    if (n < 1 || (strcmp(mode,"serial") && strcmp(mode,"race") && strcmp(mode,"critical") && strcmp(mode,"atomic"))) {
        fprintf(stderr,"Usage: %s serial|race|critical|atomic [positive_iterations]\n",argv[0]); return 1;
    }
    omp_set_dynamic(0);
    int requested = omp_get_max_threads(), actual = 1;
    double reference = 0, sum = 0;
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
                double value = contribution(i,n);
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
    double result = sum;
    int correct = fabs(sum-reference)<=1e-10*fmax(1.0,fabs(reference));
    printf("%s,%d,%d,%lld,%.9f,%.15g,%s\n",mode,requested,actual,n,seconds,result,correct?"YES":"NO");
    return strcmp(mode,"race") && !correct;
}
