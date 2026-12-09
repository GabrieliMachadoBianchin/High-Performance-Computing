#include <stdio.h>
#include <stdlib.h> // rand_r
#include <unistd.h> // getpid
#include <time.h>   // clock_gettime

#define N 268435456            // 268435456=2^28
unsigned int GLOBAL_vector[N]; // 268435456*sizeof(unsigned int)=1GByte

void init_vector()
{
 unsigned int i, myseed=getpid();

 for (i=0; i < N; i++)
     GLOBAL_vector[i] = rand_r(&myseed);
}

unsigned int count_odds()
{
 unsigned int i, num_odds=0;

 for (i=0; i < N; i++)
     if (GLOBAL_vector[i]%2 != 0) num_odds++;

 return(num_odds);
}

int main()
{
 unsigned int num_odds;

 struct timespec ts_main_begin, ts_main_end; 
 long time_main;

 struct timespec ts_begin_count_odds, ts_end_count_odds;
 long time_count_odds;

 clock_gettime(CLOCK_REALTIME, &ts_main_begin);

 init_vector();

 clock_gettime(CLOCK_REALTIME, &ts_begin_count_odds);
 num_odds=count_odds();
 clock_gettime(CLOCK_REALTIME, &ts_end_count_odds);

 printf("num_odds = %u (%.3g%%)\n", num_odds, 100.0*(float)num_odds/(float)N);
 clock_gettime(CLOCK_REALTIME, &ts_main_end);

 time_main = (ts_main_end.tv_sec*1e9 + ts_main_end.tv_nsec) - \
             (ts_main_begin.tv_sec*1e9 + ts_main_begin.tv_nsec);
 time_count_odds = (ts_end_count_odds.tv_sec*1e9 + ts_end_count_odds.tv_nsec) - \
                   (ts_begin_count_odds.tv_sec*1e9 + ts_begin_count_odds.tv_nsec);
 printf("time (ns) spent in count_odds:  %ld (%.3g%%)\n", time_count_odds, 100.0*(float)time_count_odds/(float)time_main);
 printf("time (ns) spent in main:        %ld\n", time_main);
 //printf("time (s)  spent in main:        %f\n", (float)time_main/1e9);
}
