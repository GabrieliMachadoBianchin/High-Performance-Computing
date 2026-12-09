// approximate PI; PARALLEL VERSION (cyclic approach)

#include <stdio.h>
#include <math.h>
#include <pthread.h>

#define T 100000000UL
#define W 4

double GLOBAL_sum[W];

void *aThread(void *arg)
{
 unsigned long tid=(unsigned long)arg;
 unsigned long k;
 double factor, local_sum=0.0;
 
 GLOBAL_sum[tid]=0.0;
 for (k=tid; k<T; k+=W) {
     factor = (k % 2 == 0 ? 1.0 : -1.0);
     local_sum += factor/(2*k+1);
 }
 GLOBAL_sum[tid] = local_sum;
 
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
     approxPI += GLOBAL_sum[t];
 }

 approxPI = 4.0*approxPI;
 printf("thread main: approx PI = %.20g\n", approxPI);
 printf("thread main: \"true\" PI = %.20g\n", M_PI);
 printf("thread main: abs error = %.20g\n", fabs(M_PI-approxPI));
 
 pthread_exit(NULL); 
}
