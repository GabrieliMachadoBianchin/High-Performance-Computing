// approximate PI; PARALLEL VERSION (cyclic approach)

#include <stdio.h>
#include <math.h>
#include <pthread.h>
#include <stdlib.h> // atoi

#define T 100000000UL

unsigned long W;
double *GLOBAL_sum;

void *aThread(void *arg)
{
 unsigned long tid=(unsigned long)arg;
 unsigned long k;
 double factor;
 
 GLOBAL_sum[tid]=0.0;
 for (k=tid; k<T; k+=W) {
     factor = (k % 2 == 0 ? 1.0 : -1.0);
     GLOBAL_sum[tid] += factor/(2*k+1);
 }
 
 pthread_exit(NULL);
}

int main(int argc, char **argv)
{
 unsigned long t;
 double approxPI = 0.0;

 W=atoi(argv[1]);
 GLOBAL_sum=(double*)malloc(W*sizeof(double)); // Dynamic Array created on the Heap
 pthread_t threads[W]; // Variable Leghth Array (VLA) created on the Stack and runtime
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

 free(GLOBAL_sum); 
 pthread_exit(NULL); 
}
