#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <omp.h>

int main(int argc,char **argv) {
    const char *mode=argc>1?argv[1]:"atomic";
    long long n=argc>2?atoll(argv[2]):1000000;
    if(n<1 || (strcmp(mode,"atomic") && strcmp(mode,"critical"))) return 1;
    omp_set_dynamic(0);
    int atomic_mode=!strcmp(mode,"atomic");
    double step=1.0/n,x,local_sum;
    for(int run=1;run<=10;++run) {
        double sum=0,start=omp_get_wtime(); int actual=1;
        #pragma omp parallel default(none) private(x,local_sum) firstprivate(step,n) shared(sum,actual,atomic_mode)
        {
            local_sum=0;
            #pragma omp single
            actual=omp_get_num_threads();
            #pragma omp for schedule(runtime)
            for(long long i=0;i<n;++i) {
                x=(i+0.5)*step;
                local_sum+=4.0/(1.0+x*x);
            }
            /* One synchronized merge per thread instead of one per iteration. */
            if(atomic_mode) {
                #pragma omp atomic update
                sum+=local_sum;
            } else {
                #pragma omp critical(merge)
                sum+=local_sum;
            }
        }
        double seconds=omp_get_wtime()-start,pi=sum*step;
        const char *schedule=getenv("OMP_SCHEDULE");
        printf("%s,%d,%d,%s,%d,%d,%.9f,%.15f,%s\n",mode,omp_get_max_threads(),actual,schedule?schedule:"default",run,run>3,seconds,pi,fabs(pi-3.14159265358979323846)<1e-9?"YES":"NO");
        if(fabs(pi-3.14159265358979323846)>=1e-9) return 2;
    }
    return 0;
}
