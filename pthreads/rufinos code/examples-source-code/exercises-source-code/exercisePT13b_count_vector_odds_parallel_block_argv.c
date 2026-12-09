#include <stdio.h>
#include <stdlib.h> // rand_r, atoi
#include <unistd.h> // getpid
#include <pthread.h>

#define N 268435456            // 268435456=2^28
unsigned int GLOBAL_vector[N]; // 268435456*sizeof(unsigned int)=1GByte

int W;

void init_vector()
{
 unsigned int i, myseed=getpid();

 for (i=0; i < N; i++)
     GLOBAL_vector[i] = rand_r(&myseed);
}

void *count_odds(void *arg)
{
 long tid=(long)arg;
 unsigned long i, num_odds=0;
 unsigned long begin, end;
 unsigned long slice_width, slice_remainder;

 slice_width=N/W;
 slice_remainder=N%W;

 if (tid<slice_remainder) { begin=tid*slice_width+tid; end=begin+slice_width; }
 else { begin=tid*slice_width+slice_remainder; end=begin+slice_width-1; }  
 
 //printf("thread %lu: begin = %lu end = %lu\n", tid, begin, end);
 for (i=begin; i<=end; i++)
     if (GLOBAL_vector[i]%2 != 0) num_odds++;

 return((void*)num_odds);
}

int main(int argc, char **argv)
{
 long t;
 unsigned long num_odds=0U;
 void *status;

 init_vector();

 W=atoi(argv[1]);
 pthread_t threads[W]; // Variable Leghth Array (VLA) created on the Stack and runtime
 
 for(t=0;t<W;t++)
     pthread_create(&threads[t], NULL, count_odds, (void *)t);

 for(t=0;t<W;t++) {
     pthread_join(threads[t], &status);
     num_odds += (unsigned long)status;
 }

 printf("num_odds = %lu (%.3g%%)\n", num_odds, 100.0*(float)num_odds/(float)N);

 pthread_exit(NULL);
}
