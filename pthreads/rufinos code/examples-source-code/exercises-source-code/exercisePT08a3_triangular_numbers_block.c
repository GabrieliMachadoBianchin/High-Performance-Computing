// generate sequence of triangular numbers; PARALLEL VERSION (block approach; worker defines slices (optimized))

#include <stdio.h>
#include <pthread.h>

#define N 10
#define W 11

unsigned long GLOBAL_triangulars[N];

void *aThread(void *arg)
{
 unsigned long tid=(unsigned long)arg;
 unsigned int n;
 unsigned int begin, end;
 unsigned int slice_width, slice_remainder;

 slice_width=N/W;
 slice_remainder=N%W;
 
 if (tid<slice_remainder) { begin=tid*slice_width+tid; end=begin+slice_width; }
 else { begin=tid*slice_width+slice_remainder; end=begin+slice_width-1; }  

 printf("thread %lu: begin = %u end = %u\n", tid, begin, end);
 for (n=begin; n<=end; n++)
     GLOBAL_triangulars[n] = n*(n+1)/2;
 
 pthread_exit(NULL);
}

int main()
{
 pthread_t threads[W];
 unsigned long t;
 unsigned int n;
 
 // Create the worker threads
 for(t=0;t<W;t++)     
     pthread_create(&threads[t], NULL, aThread, (void *)t);

 // Wait for the worker threads
 for(t=0; t<W; t++)
     pthread_join(threads[t], NULL);
 
 // Show triangular sequence
 for (n=0; n<N; n++)
     printf("T_%u = %lu\n", n, GLOBAL_triangulars[n]);

 pthread_exit(NULL); 
}
