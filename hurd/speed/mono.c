/* mono SECONDS: reads both clocks without a break: does one ever go back, and what was the largest step forward */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static long long rd(int c){struct timespec t;clock_gettime(c,&t);return t.tv_sec*1000000000LL+t.tv_nsec;}
int main(int c,char**v){long long a=rd(CLOCK_MONOTONIC),b=rd(CLOCK_REALTIME),e=a+atoi(v[1])*1000000000LL,back=0,worst=0,step=0,n=0;
 while(a<e){long long x=rd(CLOCK_MONOTONIC),y=rd(CLOCK_REALTIME);if(x<a){back++;if(a-x>worst)worst=a-x;}if(y<b){back++;if(b-y>worst)worst=b-y;}if(x-a>step)step=x-a;a=x;b=y;n++;}
 printf("%lld reads, went back %lld times (at most %lld ns), largest step %.3f ms\n",2*n,back,worst,step/1e6);return 0;}
