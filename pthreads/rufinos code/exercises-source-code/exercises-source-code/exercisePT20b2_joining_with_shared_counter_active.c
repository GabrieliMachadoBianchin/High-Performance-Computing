#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#include <stdatomic.h>          // works with -O2
_Atomic int GLOBAL_counter;     // works with -O2

#define W 4

void *aThread(void *arg)
{
 long tid=(long)arg;

 printf("thread %ld\n", tid);
 
 GLOBAL_counter --;	 
 
 pthread_exit(NULL);
}

int main()
{
 pthread_t threads[W];
 long t;
    
 /* Create the worker threads */
 for(t=0;t<W;t++)
     pthread_create(&threads[t], NULL, aThread, (void *)t);
 
 /* Wait for the worker threads */
 while (GLOBAL_counter != 0);

 printf("thread main: pid=%d\n", getpid()); 
 pthread_exit(NULL); 
}
