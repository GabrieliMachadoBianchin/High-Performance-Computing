// check the collatz conjecture

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h> // rand_r
//#define GET_THREAD_SEED() ({ unsigned long int p = pthread_self(); (unsigned int)(p * 0x9e3779b97f4a7c15UL ^ (p >> 32));})

#define W 4

void *aThread(void *arg)
{
 long tid=(long)arg;
 
 unsigned int seed; // specific seed for this thread
 long p, pbak, steps=0L;
 
 //seed=pthread_self();
 seed=pthread_self()+ tid * 2654435761U;
 //seed=GET_THREAD_SEED();
 pbak=p=rand_r(&seed);
 
 while (++steps) {
     if (p % 2 == 0) p = p / 2;
     else {
         if ((3*p + 1) < p) {
             printf("OVERFLOW\n");
             pthread_exit(NULL); 
         }
         else
             p = 3*p + 1;
     }
    if (p == 1) break;
 }
 
 printf("thread %ld (%lu): initial p=%ld converged in %ld steps\n", tid, pthread_self(), pbak, steps);
 
 pthread_exit(NULL); 
}

int main()
{
 pthread_t threads[W];
 long t;
   
 for(t=0;t<W;t++)
     pthread_create(&threads[t], NULL, aThread, (void *)t);

 pthread_exit(NULL); 
}
