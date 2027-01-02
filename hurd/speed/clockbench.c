/* clockbench: how long waits take, what the ways to read the time cost, what a busy machine gets done. cc -O2 clockbench.c -lpthread */
#define _GNU_SOURCE
#include <mach.h>
#include <mach/mach_host.h>
#include <mach/time_value.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <x86intrin.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e6+t.tv_nsec/1e3;}
static int cmp(const void*a,const void*b){double x=*(double*)a,y=*(double*)b;return (x>y)-(x<y);}
static void waits(const char*n,double us,int kind){double r[41];
  for(int i=0;i<41;i++){double t=now();struct timespec w={0,(long)(us*1000)};
    if(kind==0)nanosleep(&w,0);else if(kind==1)poll(0,0,us/1000);
    else{pthread_mutex_t m=PTHREAD_MUTEX_INITIALIZER;pthread_cond_t c=PTHREAD_COND_INITIALIZER;struct timespec e;clock_gettime(CLOCK_REALTIME,&e);
      e.tv_nsec+=w.tv_nsec;if(e.tv_nsec>=1000000000){e.tv_nsec-=1000000000;e.tv_sec++;}pthread_mutex_lock(&m);pthread_cond_timedwait(&c,&m,&e);pthread_mutex_unlock(&m);}
    r[i]=now()-t;}
  qsort(r,41,sizeof*r,cmp);printf("%-22s asked %6.0f  got median %8.0f  least %8.0f  most %8.0f us\n",n,us,r[20],r[0],r[40]);fflush(stdout);}
#define COST(name,n,body) do{double b=1e18;for(int q=0;q<5;q++){double t=now();for(int i=0;i<n;i++){body;}t=(now()-t)/n;if(t<b)b=t;}printf("%-40s %8.3f us\n",name,b);fflush(stdout);}while(0)
int main(void){host_t h=mach_host_self();time_value64_t v;struct timespec ts;volatile unsigned long long x=0;
  waits("nanosleep",1000,0);waits("nanosleep",2000,0);waits("nanosleep",5000,0);waits("nanosleep",10000,0);waits("nanosleep",16667,0);waits("poll",1000,1);waits("condition variable",1000,2);
  COST("rdtsc",100000,x+=__rdtsc());COST("mach_thread_self (bare trap)",20000,mach_port_deallocate(mach_task_self(),mach_thread_self()));
  COST("mach_reply_port+destroy",5000,mach_port_destroy(mach_task_self(),mach_reply_port()));
  COST("mach_port_type (message to the kernel)",5000,mach_port_type_t p;mach_port_type(mach_task_self(),h,&p));
  COST("host_get_uptime64",5000,host_get_uptime64(h,&v));COST("clock_gettime MONOTONIC",5000,clock_gettime(CLOCK_MONOTONIC,&ts));COST("clock_gettime REALTIME",5000,clock_gettime(CLOCK_REALTIME,&ts));
  double back=0,last=now();int n=0;for(int i=0;i<200000;i++){double t=now();if(t<last){n++;if(last-t>back)back=last-t;}last=t;}printf("the time went back: %d times of 200000, at most %.3f us\n",n,back);
  unsigned long long a=__rdtsc();double t=now();volatile double y=1;long k=0;while(now()-t<4e6){for(int j=0;j<100000;j++)y=y*1.0000001+0.1;k++;}
  double cyc=(double)(__rdtsc()-a);printf("busy for 4 s: %ld rounds of work, %.1f rounds per 1e9 cycles of the processor's counter, %.1f million of them per second\n",k,k/(cyc/1e9),cyc/4e6);return 0;}
