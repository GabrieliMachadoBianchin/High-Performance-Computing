#include <stdio.h>
#include <stdlib.h> // rand_r
#include <unistd.h> // getpid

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

 init_vector();

 num_odds=count_odds();

 printf("num_odds = %u (%.3g%%)\n", num_odds, 100.0*(float)num_odds/(float)N);
}
