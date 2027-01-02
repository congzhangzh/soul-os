/* SPDX-License-Identifier: MIT
 * soul-seat USER COMMAND...: run COMMAND as USER with the machine's own keyboard and mouse, on the GNU Hurd. Started as root.
 *
 * The nodes of the Hurd's console belong to root and know no chown, so this program opens them and hands over the open files:
 *   WLR_HURD_INPUT=KEYBOARD,MOUSE,PLACE, for wlroots' backend/hurd.
 * PLACE is a pipe. QEMU's vmmouse, which knows where the pointer is, answers on an I/O port that only root may read: this program
 *   reads it a hundred times a second and writes what it says. -1: no such mouse here.
 * It stays root, does nothing else, and waits for COMMAND. Then it takes the card back (the text's registers) and only after that
 *   lets go of the keyboard, at which the console draws its text. Nobody else may open /dev/cons/kbd meanwhile: the console of
 *   hurd 0.9 counts every open but only the last close, and would stay away. */
#include <errno.h>
#include <error.h>
#include <fcntl.h>
#include <grp.h>
#include <pwd.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/io.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define DEVICE "/dev/dri/card0"

/* as in the Hurd's console-client/mach-inputdev.h */
struct kd_event {
	unsigned short type;
	struct timeval time;
	union { int up; unsigned char scancode; struct { short dx, dy; } motion; } value;
};
struct place { uint32_t buttons, x, y, wheel; };

static volatile pid_t child;
static void pass_on(int sig) { if (child > 0) { kill(child, sig); } }

/* QEMU and VMware answer on this port with the registers themselves */
static void vmport(uint32_t command, uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d) {
	*a = 0x564d5868;
	*c = command;
	*d = 0x5658;
	__asm__ volatile("inl %%dx, %%eax" : "+a"(*a), "+b"(*b), "+c"(*c), "+d"(*d));
}

static uint32_t vmmouse_words(void) {
	uint32_t a, b = 0, c, d;
	vmport(40, &a, &b, &c, &d);
	return a;
}

static void vmmouse_say(uint32_t what) {
	uint32_t a, b = what, c, d;
	vmport(41, &a, &b, &c, &d);
}

static int vmmouse_open(void) {
	uint32_t a, b = 0, c, d;
	if (ioperm(0x5658, 4, 1) < 0) {
		return 0;
	}
	vmport(10, &a, &b, &c, &d);
	if (b != 0x564d5868) {
		return 0;
	}
	vmmouse_say(0x45414552);		/* start, and it tells who it is */
	if ((vmmouse_words() & 0xffff) == 0) {
		return 0;
	}
	b = 1;
	vmport(39, &a, &b, &c, &d);
	if (a != 0x3442554a) {
		return 0;
	}
	vmmouse_say(0x53424152);		/* places, not ways */
	return 1;
}

static void vmmouse_pass(int pipe) {
	for (uint32_t words; (words = vmmouse_words()) != 0;) {
		if (words >> 16 == 0xffff) {	/* it lost its place: start again */
			vmmouse_open();
			break;
		}
		if ((words & 0xffff) < 4) {
			break;
		}
		struct place p;
		p.x = 4;
		vmport(39, &p.buttons, &p.x, &p.y, &p.wheel);
		if (write(pipe, &p, sizeof(p)) < 0 && errno != EAGAIN) {
			break;
		}
	}
}

/* When nobody reads, the console's threads wait for room, and only a read wakes them, not the close. The keyboard gives exactly
 * as many events as it is asked for, or none; the mouse one less */
static void drain(int fd, int events) {
	struct kd_event e[2];
	while (fd >= 0 && read(fd, e, events * sizeof(e[0])) > 0) {
	}
}

int main(int argc, char **argv) {
	struct passwd *who;
	int place[2] = { -1, -1 }, status = 0;
	if (argc < 3) {
		error(2, 0, "soul-seat USER COMMAND...");
	}
	if (!(who = getpwnam(argv[1]))) {
		error(1, 0, "no user %s", argv[1]);
	}
	int kbd = open("/dev/cons/kbd", O_RDONLY | O_NONBLOCK);
	if (kbd < 0) {
		error(1, errno, "no /dev/cons/kbd: the Hurd's console must run with --repeat=kbd");
	}
	int mouse = open("/dev/cons/mouse", O_RDONLY | O_NONBLOCK);
	if (mouse >= 0 && vmmouse_open() && pipe(place) == 0) {
		fcntl(place[1], F_SETFL, O_NONBLOCK);
	}
	signal(SIGPIPE, SIG_IGN);
	signal(SIGTERM, pass_on);
	signal(SIGINT, pass_on);

	child = fork();
	if (child < 0) {
		error(1, errno, "fork");
	}
	if (child == 0) {
		char input[64];
		signal(SIGPIPE, SIG_DFL);
		signal(SIGTERM, SIG_DFL);
		signal(SIGINT, SIG_DFL);
		if (place[1] >= 0) {
			close(place[1]);
		}
		snprintf(input, sizeof(input), "%d,%d,%d", kbd, mouse, place[0]);
		setenv("WLR_HURD_INPUT", input, 1);
		if (initgroups(who->pw_name, who->pw_gid) < 0 || setgid(who->pw_gid) < 0 || setuid(who->pw_uid) < 0) {
			error(1, errno, "cannot become %s", who->pw_name);
		}
		execvp(argv[2], argv + 2);
		error(127, errno, "%s", argv[2]);
	}
	if (place[0] >= 0) {
		close(place[0]);
	}
	for (;;) {
		pid_t p = waitpid(child, &status, place[1] >= 0 ? WNOHANG : 0);
		if (p == child || (p < 0 && errno != EINTR)) {
			break;
		}
		if (place[1] >= 0) {
			vmmouse_pass(place[1]);
			nanosleep(&(struct timespec){ .tv_nsec = 10000000 }, NULL);
		}
	}
	child = 0;
	if (place[1] >= 0) {
		vmmouse_say(0xf5);		/* stop */
	}
	drain(kbd, 1);
	drain(mouse, 2);
	if (system("settrans -afg " DEVICE) != 0) {
		error(0, 0, "the server behind " DEVICE " did not go");
	}
	drain(kbd, 1);
	drain(mouse, 2);
	return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}
