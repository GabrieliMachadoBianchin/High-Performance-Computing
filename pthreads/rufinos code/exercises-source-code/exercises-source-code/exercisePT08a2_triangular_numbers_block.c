// generate sequence of triangular numbers; PARALLEL VERSION (block approach; main defines slices (otimized))

#include <stdio.h>
#include <pthread.h>

#define N 10
#define W 3

typedef struct {
    unsigned int begin;
    unsigned int end;
} slice_t;
slice_t GLOBAL_slices[W];

unsigned long GLOBAL_triangulars[N];

void *aThread(void *arg)
{
 unsigned long tid=(unsigned long)arg;
 unsigned int n;
 
 printf("thread %lu: begin = %u end = %u\n", tid, GLOBAL_slices[tid].begin, GLOBAL_slices[tid].end);
 for (n=GLOBAL_slices[tid].begin; n<=GLOBAL_slices[tid].end; n++)
     GLOBAL_triangulars[n] = n*(n+1)/2;
 
 pthread_exit(NULL);
}

int main()
{
 pthread_t threads[W];
 unsigned long t;
 unsigned int n;
 unsigned int slice_width, slice_remainder;
  
 slice_width=N/W;
 slice_remainder=N%W; 
 
 // Create the worker threads
 for(t=0;t<W;t++){

     if (t<slice_remainder) { GLOBAL_slices[t].begin=t*slice_width+t; GLOBAL_slices[t].end=GLOBAL_slices[t].begin+slice_width; }
     else { GLOBAL_slices[t].begin=t*slice_width+slice_remainder; GLOBAL_slices[t].end=GLOBAL_slices[t].begin+slice_width-1; }
     
     pthread_create(&threads[t], NULL, aThread, (void *)t);
 }

 // Wait for the worker threads
 for(t=0; t<W; t++)
     pthread_join(threads[t], NULL);
 
 // Show triangular sequence
 for (n=0; n<N; n++)
     printf("T_%u = %lu\n", n, GLOBAL_triangulars[n]);

 pthread_exit(NULL); 
}
