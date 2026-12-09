// check the collatz conjecture

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h> // rand_r

#define W 4

void *aThread(void *arg)
{
 unsigned int seed; // specific seed for this thread
 long tid=(long)arg, p, steps=0L;
 
 seed=pthread_self() + tid * 2654435761U;
 p=rand_r(&seed);
 
 while (++steps) {
     if (p % 2 == 0) p = p / 2;
     else {
         if ((3*p + 1) < p) {
             steps=-1;
             break;
         }
         else
             p = 3*p + 1;
     }
     if (p == 1) break;
 }
 
 pthread_exit((void*)steps); 
}

int main()
{
 pthread_t threads[W];
 long t; void *status;
   
 for(t=0;t<W;t++)
     pthread_create(&threads[t], NULL, aThread, NULL);
 
 for(t=0;t<W;t++){
     pthread_join(threads[t], &status);
     printf("thread %ld: converged in %ld steps\n", t, (long)status);
 } 

 pthread_exit(NULL); 
}   
