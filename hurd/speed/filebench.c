/* files [FOLDER]: what each step of creating and deleting a file costs, best and median of 300, microseconds */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e6+t.tv_nsec/1e3;}
static int cmp(const void*a,const void*b){double x=*(double*)a,y=*(double*)b;return (x>y)-(x<y);}
#define N 300
#define S(name,pre,body,post) do{static double r[N];for(int i=0;i<N;i++){pre;double t=now();body;r[i]=now()-t;post;}qsort(r,N,sizeof*r,cmp);printf("%-34s best %8.2f  median %8.2f  p90 %8.2f\n",name,r[0],r[N/2],r[N*9/10]);}while(0)
int main(int c,char**v){if(c>1&&chdir(v[1])){perror(v[1]);return 1;}int f,g;struct stat s;char ch=1;
 f=open("there",O_CREAT|O_RDWR,0600);write(f,"x",1);
 S("open, not there (ENOENT)",,open("nothere",O_RDONLY),);
 S("open O_CREAT, new file",,g=open("x",O_CREAT|O_WRONLY,0600),close(g);unlink("x"));
 S("close it",g=open("x",O_CREAT|O_WRONLY,0600),close(g),unlink("x"));
 S("unlink an empty file",g=open("x",O_CREAT|O_WRONLY,0600);close(g),unlink("x"),);
 S("unlink a file still open",g=open("x",O_CREAT|O_WRONLY,0600),unlink("x"),close(g));
 S("the last close of a deleted file",g=open("x",O_CREAT|O_WRONLY,0600);unlink("x"),close(g),);
 S("link",,link("there","l"),unlink("l"));S("unlink a link",link("there","l"),unlink("l"),);close(open("r1",O_CREAT|O_WRONLY,0600));S("rename",,if(rename(i&1?"r2":"r1",i&1?"r1":"r2")){perror("rename");exit(1);},);
 S("mkdir",,mkdir("d",0700),rmdir("d"));S("rmdir",mkdir("d",0700),rmdir("d"),);S("chmod",,fchmod(f,i&1?0600:0700),);
 S("fstat",,fstat(f,&s),);S("lseek",,lseek(f,0,SEEK_CUR),);S("pread 1 byte",,pread(f,&ch,1,0),);S("append 1 byte",,pwrite(f,&ch,1,i),);
 close(f);unlink("there");unlink("r1");unlink("r2");return 0;}
