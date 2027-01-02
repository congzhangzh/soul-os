/* signal-read ROUNDS RESTART WAIT1 WAIT2 SIGNALS, for example: signal-read 100 1 2000 2000 1
   A child sends SIGNALS signals while the parent waits in read(), waits WAIT2 us and writes the round's number into the pipe. Does the parent get it?
   RESTART 1: SA_RESTART, as bash has it. One letter a round: . right, L nothing, o something else.
   On a processor with AMX and a kernel without ../patches/gnumach-4-amx.patch each round is an L. Build: gcc -O1 -o signal-read signal-read.c */
#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
/* a handler that does real work uses the vector registers; here it fills all sixteen */
static void h(int s) { (void)s;
  asm volatile("pcmpeqd %%xmm0,%%xmm0; movdqa %%xmm0,%%xmm1; movdqa %%xmm0,%%xmm2; movdqa %%xmm0,%%xmm3; movdqa %%xmm0,%%xmm4; movdqa %%xmm0,%%xmm5; movdqa %%xmm0,%%xmm6; movdqa %%xmm0,%%xmm7; movdqa %%xmm0,%%xmm8; movdqa %%xmm0,%%xmm9; movdqa %%xmm0,%%xmm10; movdqa %%xmm0,%%xmm11; movdqa %%xmm0,%%xmm12; movdqa %%xmm0,%%xmm13; movdqa %%xmm0,%%xmm14; movdqa %%xmm0,%%xmm15"
    : : : "xmm0","xmm1","xmm2","xmm3","xmm4","xmm5","xmm6","xmm7","xmm8","xmm9","xmm10","xmm11","xmm12","xmm13","xmm14","xmm15"); }
int main(int c, char **v) {
  if (c < 6) return 2;
  int rounds = atoi(v[1]), w1 = atoi(v[3]), w2 = atoi(v[4]), kills = atoi(v[5]), lost = 0, old = 0, err = 0, last = 0, intr = 0, code = 0; static char map[400];
  struct sigaction s; memset(&s, 0, sizeof s); s.sa_handler = h; s.sa_flags = atoi(v[2]) ? SA_RESTART : 0; sigaction(SIGUSR1, &s, 0); sigaction(SIGCHLD, &s, 0);
  for (int i = 0; i < rounds; i++) {
    int p[2], st, n = 0; char buf[99], want[16]; ssize_t r; sprintf(want, "%05d", i);
    if (pipe(p)) { perror("pipe"); return 2; }
    pid_t me = getpid(), k = fork(); if (k < 0) { perror("fork"); return 2; }
    if (!k) { close(p[0]); if (w1) usleep(w1); for (int j = 0; j < kills; j++) kill(me, SIGUSR1); if (w2) usleep(w2); _exit(write(p[1], want, 5) == 5 ? 0 : 100); }
    close(p[1]);
    for (;;) { r = read(p[0], buf + n, sizeof buf - n); if (r > 0) { n += r; continue; } if (r < 0 && errno == EINTR) { intr++; continue; } if (r < 0) { err++; last = errno; } break; }
    close(p[0]); while (waitpid(k, &st, 0) < 0 && errno == EINTR) ;
    if (st) code++;
    char m = '.'; if (n == 0) { lost++; m = 'L'; } else if (n != 5 || memcmp(buf, want, 5)) { old++; m = 'o'; }
    if (i < 300) map[i] = m;
  }
  printf("restart %s w1 %d w2 %d kills %d: %d rounds, %d LOST, %d OLD, %d EINTR, %d errors (%d), %d children with a code\n  %.110s\n", v[2], w1, w2, kills, rounds, lost, old, intr, err, last, code, map);
  return 0;
}
