#/* feature macros for header-only termbox */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#ifndef _XOPEN_SOURCE
#define _XOPEN_SOURCE 700
#endif
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "termbox2.h"

#include "convertfile.h"

volatile sig_atomic_t stop_now = 0;
static void sigint_handler(int sig) {
	(void)sig;
	stop_now = 1;
}

static long timespec_to_ms(const struct timespec *t) {
	return t->tv_sec * 1000L + t->tv_nsec / 1000000L;
}

int main(int argc, char **argv) {
	const char *base =
		argc > 1 ? argv[1] : "../b025fe84-7fa2-4ad3-95e6-f3348fc00a1b";
	char **names = NULL;
	int n = 0;
	/* record played frames for verification: pointers into `names` */
	int played_cap = 128;
	char **played = malloc(sizeof(char *) * played_cap);
	int played_n = 0;
	if (!played) {
		played_cap = 0;
		played = NULL;
	}

	if (GetAllFileNames(base, &names, &n) != 0) {
		fprintf(stderr, "failed to scan: %s\n", base);
		return 1;
	}
	if (n == 0) {
		fprintf(stderr, "no frames found in %s\n", base);
		FreeNames(names, n);
		return 1;
	}

	qsort(names, n, sizeof(char *), CompareByFrameNumber);

	/* pre-scan all frames to compute maximum frame width/height to avoid
	   per-frame centering jitter (left/right/up/down shake) */
	int max_frame_w = 0;
	int max_frame_h = 0;
	for (int pi = 0; pi < n; pi++) {
		char fullpath[4096];
		/*	append fullpath  */
		snprintf(fullpath, sizeof(fullpath), "%s%s", base, names[pi]);
		FILE *pf = fopen(fullpath, "r");
		if (!pf)
			continue;
		if (fseek(pf, 0, SEEK_END) != 0) {
			fclose(pf);
			continue;
		}
		long psz = ftell(pf);
		if (psz < 0) {
			fclose(pf);
			continue;
		}
		rewind(pf);
		char *pbuf = malloc((size_t)psz + 1);
		if (!pbuf) {
			fclose(pf);
			continue;
		}
		size_t pgot = fread(pbuf, 1, (size_t)psz, pf);
		pbuf[pgot] = '\0';
		fclose(pf);

		int cur_w = 0;
		int cur_h = 0;
		if (pgot == 0) {
			cur_w = 0;
			cur_h = 0;
		} else {
			int line_len = 0;
			for (size_t k = 0; k < pgot; k++) {
				char c = pbuf[k];
				if (c == '\n') {
					if (line_len > cur_w)
						cur_w = line_len;
					line_len = 0;
					cur_h++;
				} else {
					line_len++;
				}
			}
			if (line_len > 0) {
				if (line_len > cur_w)
					cur_w = line_len;
				cur_h++;
			}
		}
		if (cur_w > max_frame_w)
			max_frame_w = cur_w;
		if (cur_h > max_frame_h)
			max_frame_h = cur_h;
		free(pbuf);
	}
	// if (n > 0) {
	// 	for (int i = 0; i < n; i++)
	// 		printf("%s\n", names[i]);
	// }
	// FreeNames(names, n);
	// return 0;

	signal(SIGINT, sigint_handler);

	if (tb_init() != TB_OK) {
		fprintf(stderr, "termbox init failed\n");
		FreeNames(names, n);
		return 1;
	}

	const int fps = 24;
	const int frame_ms = 1000 / fps; /* integer ms per frame (~33) */

	struct tb_event ev;
	for (int i = 0; i < n && !stop_now; i++) {
		/* build full path */
		char fullpath[4096];
		snprintf(fullpath, sizeof(fullpath), "%s%s", base, names[i]);

		FILE *f = fopen(fullpath, "r");
		if (!f)
			continue;
		if (fseek(f, 0, SEEK_END) != 0) {
			fclose(f);
			continue;
		}
		long sz = ftell(f);
		if (sz < 0) {
			fclose(f);
			continue;
		}
		rewind(f);
		char *buf = malloc((size_t)sz + 1);
		if (!buf) {
			fclose(f);
			continue;
		}
		size_t got = fread(buf, 1, (size_t)sz, f);
		buf[got] = '\0';
		fclose(f);

		/* split lines in-place */
		int cap = 512;
		char **lines = malloc(sizeof(char *) * cap);
		int nlines = 0;
		char *tok = strtok(buf, "\n");
		while (tok) {
			if (nlines >= cap) {
				cap *= 2;
				char **tmp = realloc(lines, sizeof(char *) * cap);
				if (!tmp)
					break;
				lines = tmp;
			}
			lines[nlines++] = tok;
			tok = strtok(NULL, "\n");
		}

		/* compute frame size */
		int frame_w = 0;
		for (int y = 0; y < nlines; y++) {
			int l = (int)strlen(lines[y]);
			if (l > frame_w)
				frame_w = l;
		}
		int frame_h = nlines;

		/* render */
		struct timespec t0, t1;
		clock_gettime(CLOCK_MONOTONIC, &t0);

		tb_clear();
		int w = tb_width();
		int h = tb_height();

		/* base offsets computed from the global max frame size to avoid
		   per-frame centering jitter */
		int base_off_x = (w - max_frame_w) / 2;
		if (base_off_x < 0)
			base_off_x = 0;
		int base_off_y = (h - max_frame_h) / 2;
		if (base_off_y < 0)
			base_off_y = 0;

		/* use a fixed left offset (base_off_x) to avoid per-frame horizontal
		   jitter; keep vertical centering inside the fixed box */
		int off_x = base_off_x;
		int off_y = base_off_y + (max_frame_h - frame_h) / 2;
		if (off_y < base_off_y)
			off_y = base_off_y;

		for (int y = 0; y < nlines && (off_y + y) < h; y++) {
			/* simple span handling: print segments, yellow for <span>..</span>
			 */
			const char *s = lines[y];
			int x = off_x;
			int in_span = 0;
			for (size_t k = 0; s && s[k]; k++) {
				if (!in_span && strncmp(&s[k], "<span>", 6) == 0) {
					in_span = 1;
					k += 5;
					continue;
				}
				if (in_span && strncmp(&s[k], "</span>", 7) == 0) {
					in_span = 0;
					k += 6;
					continue;
				}
				if (in_span)
					tb_print(x, off_y + y, TB_YELLOW, TB_DEFAULT,
							 (char[]){s[k], '\0'});
				else
					tb_print(x, off_y + y, TB_WHITE, TB_DEFAULT,
							 (char[]){s[k], '\0'});
				x++;
			}
		}
		tb_present();

		/* record the filename of the frame we just presented */
		if (played_cap == 0) {
			played_cap = 8;
			played = malloc(sizeof(char *) * played_cap);
			if (!played) {
				played_cap = 0;
			}
		}
		if (played && played_n >= played_cap) {
			int newcap = played_cap * 2;
			char **tmp = realloc(played, sizeof(char *) * newcap);
			if (tmp) {
				played = tmp;
				played_cap = newcap;
			}
		}
		if (played)
			played[played_n++] = names[i];

		clock_gettime(CLOCK_MONOTONIC, &t1);
		long elapsed_ms = timespec_to_ms(&t1) - timespec_to_ms(&t0);
		int wait_ms = frame_ms - (int)elapsed_ms;
		if (wait_ms < 0)
			wait_ms = 0;

		/* wait for events up to wait_ms; if key pressed, exit early */
		int rc = tb_peek_event(&ev, wait_ms);
		if (rc == TB_OK) {
			if (ev.type == TB_EVENT_KEY) {
				stop_now = 1;
			}
			/* if resize, just continue; next loop will re-render using new size
			 */
		}

		free(buf);
		free(lines);
	}

	tb_shutdown();

	// /* output recorded frame order for verification */
	// for (int j = 0; j < played_n; j++) {
	// 	printf("frame_%d:%s\n", j + 1, played[j]);
	// }

	FreeNames(names, n);
	free(played);
	return 0;
}
