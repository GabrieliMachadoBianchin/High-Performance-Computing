// approximate PI; PARALLEL VERSION (block approach; worker defines slices (optimized)))

#include <stdio.h>
#include <math.h>
#include <pthread.h>

#define T 100000000UL
#define W 4

typedef struct {
    double sum;                // 8 bytes
    unsigned char padding[56]; // 56 bytes
} sum_t;   
sum_t GLOBAL_sum[W];

void *aThread(void *arg)
{
 unsigned long tid=(unsigned long)arg;
 unsigned long begin, end;
 unsigned long slice_width, slice_remainder;
 unsigned long k;
 double factor = 1.0;
 
 slice_width=T/W;
 slice_remainder=T%W;

 if (tid<slice_remainder) { begin=tid*slice_width+tid; end=begin+slice_width; }
 else { begin=tid*slice_width+slice_remainder; end=begin+slice_width-1; }  
 
 printf("thread %lu: begin = %lu end = %lu\n", tid, begin, end);
 GLOBAL_sum[tid].sum=0.0;
 if (begin % 2 != 0) factor = -1.0;
 for (k=begin; k<=end; k++) {
     GLOBAL_sum[tid].sum += factor/(2*k+1);
     factor = -factor;
 }

 pthread_exit(NULL);
}

int main()
{
 pthread_t threads[W];
 unsigned long t;
 double approxPI = 0.0;
    
 for(t=0;t<W;t++)
     pthread_create(&threads[t], NULL, aThread, (void *)t);

 for(t=0; t<W; t++) {
     pthread_join(threads[t], NULL);
     approxPI += GLOBAL_sum[t].sum;
 }

 approxPI = 4.0*approxPI;
 printf("thread main: approx PI = %.20g\n", approxPI);
 printf("thread main: \"true\" PI = %.20g\n", M_PI);
 printf("thread main: abs error = %.20g\n", fabs(M_PI-approxPI));
 
 pthread_exit(NULL); 
}
