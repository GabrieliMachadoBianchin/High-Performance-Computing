#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#define W 4

pthread_barrier_t GLOBAL_barrier;

void *aThread(void *arg)
{
 long tid=(long)arg;

 printf("thread %ld: Hello World !\n", tid);
 
 // barrier
 pthread_barrier_wait(&GLOBAL_barrier);
 
 pthread_exit(NULL); 
}

int main()
{
 pthread_t threads[W];
 long t;

 /* Initialize the barrier */   
 pthread_barrier_init(&GLOBAL_barrier, NULL, W+1);
 
 /* Create the worker threads */
 for(t=0;t<W;t++){
     //printf("thread main: creating thread %ld\n", t);
     pthread_create(&threads[t], NULL, aThread, (void *)t);
 }
 
 // barrier
 pthread_barrier_wait(&GLOBAL_barrier);
 
 printf("thread main: all worker threads completed: exiting\n"); 
 pthread_barrier_destroy(&GLOBAL_barrier);
 pthread_exit(NULL); 
}
