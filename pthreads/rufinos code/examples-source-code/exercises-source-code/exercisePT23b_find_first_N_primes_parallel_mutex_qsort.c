// execute with:
// ./exercisePT23b_find_first_N_primes_parallel_mutex_qsort.exe > primes23b.txt
// cmp primes23a.txt primes23b.txt

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define W 8

//takes <5s
//#define P 1000000
#define P 100

// takes 55s
//#define P 10000000

unsigned long GLOBAL_n=0;
pthread_mutex_t GLOBAL_mutex_n=PTHREAD_MUTEX_INITIALIZER;

unsigned long GLOBAL_found=0, GLOBAL_v[P+W-1];
pthread_mutex_t GLOBAL_mutex_found=PTHREAD_MUTEX_INITIALIZER;

char isPrime(unsigned long n)
{
    if (n == 2 || n == 3) return 1;

    if (n <= 1 || n % 2 == 0 || n % 3 == 0) return 0;

    for (unsigned long i = 5; i * i <= n; i += 6)
        if (n % i == 0 || n % (i + 2) == 0)  return 0;

    return 1;
}

int compare_primes(const void *a, const void *b)
{
    if (*(unsigned long*)a < *(unsigned long*)b) return(-1);
    else if (*(unsigned long*)a > *(unsigned long*)b) return(1);
    else return(0);
}

void *aThread(void *arg)
{
 long tid=(long)arg;
 char isprime;
 unsigned long number, checks=0, found=0;

 while (1) {

    // get a number to check
    pthread_mutex_lock(&GLOBAL_mutex_n);
    number = GLOBAL_n;
    GLOBAL_n++;
    pthread_mutex_unlock(&GLOBAL_mutex_n);

    // check if it is prime
    checks++;
    isprime=isPrime(number);

    // if number is prime store it, and account for it
    if (isprime) {
        //printf("%05ld\n", number);
        found++;
        pthread_mutex_lock(&GLOBAL_mutex_found);
        GLOBAL_v[GLOBAL_found]=number;
        GLOBAL_found++;
        // if P primes already found, break the loop and exit
        if (GLOBAL_found >= P) {        
            pthread_mutex_unlock(&GLOBAL_mutex_found);  
            break;
        }
        pthread_mutex_unlock(&GLOBAL_mutex_found);   
    }
 }
 
 //printf("thread %ld: %lu checks and %lu primes found\n", tid, checks, found);
 pthread_exit((void*)NULL);
}

int main()
{
    pthread_t threads[W];
    long t;
          
    for(t=0;t<W;t++)
        pthread_create(&threads[t], NULL, aThread, (void *)t);
   
    for(t=0; t<W; t++)
        pthread_join(threads[t], NULL);
 
    // the array of primes may not be sorted; sort it
    qsort(&GLOBAL_v, P+W-1, sizeof(unsigned long), compare_primes);

    // show the array of primes (only the first P cells)
    for (unsigned long i=0; i<P; i++)
        printf("%05ld\n", GLOBAL_v[i]);
 
    //printf("thread main: %ld primes found\n", GLOBAL_found);
    pthread_exit(NULL);
}
