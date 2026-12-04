/* stereosplit-mixer A.pcm B.pcm OUT.pcm
 * Two S16_LE 44.1k stereo FIFOs in; each downmixed to mono; A -> left, B -> right; 10 ms chunks out.
 * Silence is written continuously so the receiver never starves. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define FRAMES 441                 /* 10 ms at 44.1 kHz */
#define CHUNK (FRAMES * 4)
#define MAX_BUF 17640              /* keep at most 100 ms per room */
#define READ_SZ 8192
#define NS 1000000000LL

struct room {
	int fd;
	uint8_t buf[MAX_BUF + READ_SZ];
	size_t len;
	int64_t last_data;
};

static int64_t now_ns(void)
{
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec * NS + t.tv_nsec;
}

static void trim(struct room *r)
{
	if (r->len > MAX_BUF) {
		size_t drop = (r->len - MAX_BUF) & ~(size_t)3;
		memmove(r->buf, r->buf + drop, r->len - drop);
		r->len -= drop;
	}
}

static void drain(struct room *r, int64_t now)
{
	for (;;) {
		trim(r);
		ssize_t n = read(r->fd, r->buf + r->len, READ_SZ);
		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0)
			break;
		r->len += n;
		r->last_data = now;
	}
	if (r->len && r->len < CHUNK && now - r->last_data > NS / 2)
		r->len = 0;            /* stale partial chunk */
}

/* write the mono downmix of one chunk into the given channel (0 = left, 1 = right) */
static int take(struct room *r, uint8_t *out, int ch)
{
	if (r->len < CHUNK)
		return 0;
	for (int i = 0; i < FRAMES; i++) {
		const uint8_t *p = r->buf + i * 4;
		int l = (int16_t)(p[0] | p[1] << 8), rt = (int16_t)(p[2] | p[3] << 8);
		int m = (l + rt) >> 1;
		out[i * 4 + ch * 2] = m & 0xff;
		out[i * 4 + ch * 2 + 1] = (m >> 8) & 0xff;
	}
	memmove(r->buf, r->buf + CHUNK, r->len - CHUNK);
	r->len -= CHUNK;
	return 1;
}

int main(int argc, char **argv)
{
	if (argc != 4) {
		fprintf(stderr, "usage: %s A.pcm B.pcm OUT.pcm\n", argv[0]);
		return 2;
	}
	signal(SIGPIPE, SIG_IGN);

	static struct room a, b;
	a.fd = open(argv[1], O_RDONLY | O_NONBLOCK);
	b.fd = open(argv[2], O_RDONLY | O_NONBLOCK);
	if (a.fd < 0 || b.fd < 0) {
		perror("open input");
		return 1;
	}

	int out = -1;
	int64_t next_try = 0, tick = now_ns();
	uint8_t chunk[CHUNK];

	for (;;) {
		int64_t now = now_ns();
		drain(&a, now);
		drain(&b, now);
		memset(chunk, 0, CHUNK);
		take(&a, chunk, 0);
		take(&b, chunk, 1);

		if (out < 0 && now >= next_try) {
			out = open(argv[3], O_WRONLY | O_NONBLOCK);
			if (out < 0)
				next_try = now + NS;
		}
		if (out >= 0 && write(out, chunk, CHUNK) < 0 && errno == EPIPE) {
			close(out);
			out = -1;
		}

		tick += NS / 100;
		int64_t late = now_ns() - tick;
		if (late > NS)
			tick = now_ns();
		else if (late < 0) {
			struct timespec t = { tick / NS, tick % NS };
			clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &t, NULL);
		}
	}
}
