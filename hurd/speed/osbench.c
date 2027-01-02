/* osbench: what the system costs, not the processor. One number per line, microseconds unless said otherwise; the median of several rounds.
   cc -O2 -o osbench osbench.c -lpthread ; ./osbench [FOLDER] */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e6+t.tv_nsec/1e3;}
static int cmp(const void*a,const void*b){double x=*(double*)a,y=*(double*)b;return (x>y)-(x<y);}
#define ROUNDS 7
#define BENCH(name,n,body) do{double r[ROUNDS];for(int q=0;q<ROUNDS;q++){double t0_=now();for(int i=0;i<(n);i++){body;}r[q]=(now()-t0_)/(n);}\
 qsort(r,ROUNDS,sizeof*r,cmp);printf("%-34s %12.3f\n",name,r[ROUNDS/2]);fflush(stdout);}while(0)
static void die(const char*w){perror(w);exit(1);}
static int pa[2],pb[2];
static void*echo(void*x){char c;int*f=x;while(read(f[0],&c,1)==1)if(write(f[1],&c,1)!=1)break;return 0;}
static void*nop(void*x){return x;}
int main(int ac,char**av){
  char f[512],c=1;snprintf(f,sizeof f,"%s/osbench.tmp",ac>1?av[1]:".");
  static char buf[1<<20];memset(buf,7,sizeof buf);
  volatile double x=1;BENCH("processor: 1000 float steps",2000,for(int k=0;k<1000;k++)x=x*1.0000001+0.1);
  BENCH("memory copy 1 MB",50,memmove(buf,buf+4096,sizeof buf-4096));
  BENCH("clock_gettime",20000,struct timespec t;clock_gettime(CLOCK_REALTIME,&t));
  BENCH("getppid",2000,getppid());
  int fd=open(f,O_RDWR|O_CREAT|O_TRUNC,0600);if(fd<0)die(f);
  if(write(fd,buf,sizeof buf)!=sizeof buf)die("write");
  BENCH("read 1 byte, file in memory",2000,if(pread(fd,&c,1,i)!=1)die("pread"));
  BENCH("read 64 KB, file in memory",300,if(pread(fd,buf,65536,0)!=65536)die("pread"));
  BENCH("write 64 KB, file in memory",300,if(pwrite(fd,buf,65536,0)!=65536)die("pwrite"));
  struct stat s;BENCH("stat",2000,if(stat(f,&s))die("stat"));
  BENCH("open and close",1000,int g=open(f,O_RDONLY);if(g<0)die("open");close(g));
  char g[600];snprintf(g,sizeof g,"%s.x",f);
  BENCH("create and delete a file",200,int h=open(g,O_CREAT|O_WRONLY,0600);if(h<0)die("creat");close(h);unlink(g));
  BENCH("mmap, touch 1 MB, munmap",50,char*m=mmap(0,1<<20,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);if(m==MAP_FAILED)die("mmap");for(int k=0;k<1<<20;k+=4096)m[k]=1;munmap(m,1<<20));
  if(pipe(pa)||pipe(pb))die("pipe");
  BENCH("pipe, 1 byte to myself",1000,if(write(pa[1],&c,1)!=1||read(pa[0],&c,1)!=1)die("pipe"));
  struct pollfd p={pa[0],POLLIN,0};BENCH("poll, nothing there",1000,poll(&p,1,0));
  pthread_t t;BENCH("thread: start and join",300,if(pthread_create(&t,0,nop,0))die("thread");pthread_join(t,0));
  int e1[2]={pa[0],pb[1]};if(pthread_create(&t,0,echo,e1))die("thread");
  BENCH("pipe, there and back, 2 threads",500,if(write(pa[1],&c,1)!=1||read(pb[0],&c,1)!=1)die("pp"));
  int sv[2];if(socketpair(AF_UNIX,SOCK_STREAM,0,sv))die("socketpair");
  pid_t k=fork();if(!k){close(sv[0]);while(read(sv[1],&c,1)==1)if(write(sv[1],&c,1)!=1)break;_exit(0);}
  close(sv[1]);BENCH("local socket, there and back, 2 pr.",500,if(write(sv[0],&c,1)!=1||read(sv[0],&c,1)!=1)die("sock"));
  close(sv[0]);waitpid(k,0,0);
  BENCH("fork, exit, wait",50,pid_t q2=fork();if(!q2)_exit(0);if(q2<0)die("fork");waitpid(q2,0,0));
  const char*tr=access("/bin/true",X_OK)?"/usr/bin/true":"/bin/true";
  BENCH("fork, exec true, wait",30,pid_t q2=fork();if(!q2){execl(tr,"true",(char*)0);_exit(1);}if(q2<0)die("fork");waitpid(q2,0,0));
  struct timespec w={0,1000000};BENCH("sleep of 1 ms takes",20,nanosleep(&w,0));
  close(fd);unlink(f);return 0;}
