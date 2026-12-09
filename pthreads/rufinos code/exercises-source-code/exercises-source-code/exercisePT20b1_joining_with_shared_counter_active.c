#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#define W 4

int GLOBAL_counter = W;             // A: does not work with -O2
//volatile int GLOBAL_counter = W;  // B: works with -O2
pthread_mutex_t GLOBAL_counter_mutex = PTHREAD_MUTEX_INITIALIZER;

void *aThread(void *arg)
{
 long tid=(long)arg;

 printf("thread %ld\n", tid);
 
 pthread_mutex_lock (&GLOBAL_counter_mutex);
 GLOBAL_counter --;	 
 pthread_mutex_unlock (&GLOBAL_counter_mutex);
 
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
 pthread_mutex_destroy(&GLOBAL_counter_mutex);
 pthread_exit(NULL); 
}
