#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#define W 4

//char GLOBAL_flags[W];             // A: does not work with -O2
//volatile char GLOBAL_flags[W];    // B: works with -O2

#include <stdatomic.h>            // C: works with -O2
_Atomic char GLOBAL_flags[W];     // C: works with -O2

void *aThread(void *arg)
{
 long tid=(long)arg;

 printf("thread %ld\n", tid);
 GLOBAL_flags[tid]=0;
 
 pthread_exit(NULL);
}

int main()
{
 pthread_t threads[W];
 long t;
    
 /* Create the worker threads */
 for(t=0;t<W;t++){
     GLOBAL_flags[t]=1;
     pthread_create(&threads[t], NULL, aThread, (void *)t);
 }

 /* Wait for the worker threads */
 for(t=0;t<W;t++)
    while(GLOBAL_flags[t]);
 
 printf("thread main: pid=%d\n", getpid()); 
 pthread_exit(NULL); 
}
