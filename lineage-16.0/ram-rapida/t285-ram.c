/*
 * Keeps the DDR of the SM-T285 at 640 MHz while the screen is on.
 *
 * The kernel lowers it to 192 MHz in early_suspend and raises it only in late_resume. Android 9
 * asks for "mem" about ten times a second even with the screen on, so the kernel lowers the clock
 * again right after boot and after every real suspend, and the tablet gets twice as slow.
 *
 * There is no event to wait for, so this looks at the backlight twice a second. A timer does not
 * keep the tablet awake: with the CPU suspended this does not run.
 *
 * Static, no libc. usage: t285-ram [prefix for the two paths, only for the test]
 */
typedef unsigned int u32;

static long sys3(long n, long a, long b, long c)
{
	register long r7 __asm__("r7") = n;
	register long r0 __asm__("r0") = a;
	register long r1 __asm__("r1") = b;
	register long r2 __asm__("r2") = c;

	__asm__ volatile("svc #0" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2) : "memory", "cc");
	return r0;
}
#define NR_read 3
#define NR_write 4
#define NR_open 5
#define NR_close 6
#define NR_nanosleep 162
#define O_RDONLY 0
#define O_WRONLY 1
#define O_CLOEXEC 02000000

#define TICKS_PER_SEC 2
#define REPEAT (10 * TICKS_PER_SEC)	/* a late early_suspend can still lower the clock */
#define OFF_DELAY (10 * TICKS_PER_SEC)

static char bright[256], dfs[256];

static void path(char *out, const char *prefix, const char *p)
{
	u32 n = 0;

	while (prefix && *prefix && n < 128)
		out[n++] = *prefix++;
	while (*p && n < 255)
		out[n++] = *p++;
	out[n] = 0;
}

/* 1 on, 0 off, -1 unknown */
static int screen(void)
{
	char b[8];
	long fd = sys3(NR_open, (long)bright, O_RDONLY | O_CLOEXEC, 0), n;

	if (fd < 0)
		return -1;
	n = sys3(NR_read, fd, (long)b, sizeof(b));
	sys3(NR_close, fd, 0, 0);
	if (n <= 0 || b[0] < '0' || b[0] > '9')
		return -1;
	return b[0] != '0';
}

static int ddr(const char *mhz)
{
	long fd = sys3(NR_open, (long)dfs, O_WRONLY | O_CLOEXEC, 0), n;

	if (fd < 0)
		return -1;
	n = sys3(NR_write, fd, (long)mhz, 3);
	sys3(NR_close, fd, 0, 0);
	return n == 3 ? 0 : -1;
}

__attribute__((noreturn, used)) void start_c(long *sp)
{
	const char *prefix = sp[0] > 1 ? (const char *)sp[2] : 0;
	const long half[2] = { 0, 1000000000L / TICKS_PER_SEC };
	int on_ticks = 0, off_ticks = 0, seen_on = 0;

	path(bright, prefix, "/sys/class/backlight/panel/brightness");
	path(dfs, prefix, "/dev/sprd_scenario_dfs");

	for (;;) {
		int s = screen();

		if (s) {	/* unknown counts as on: slow is worse than a little power */
			/* right away, after 1 s and 3 s, then every REPEAT */
			if (on_ticks == 0 || on_ticks == TICKS_PER_SEC ||
			    on_ticks == 3 * TICKS_PER_SEC || on_ticks == REPEAT) {
				if (ddr("640") < 0)
					on_ticks = -1;	/* not ready yet: try on the next tick */
				else if (on_ticks == REPEAT)
					on_ticks = 3 * TICKS_PER_SEC;
			}
			on_ticks++;
			off_ticks = 0;
			seen_on |= s > 0;
		} else {
			on_ticks = 0;
			if (off_ticks <= OFF_DELAY)
				off_ticks++;
			if (off_ticks == OFF_DELAY && seen_on)
				ddr("192");
		}
		sys3(NR_nanosleep, (long)half, 0, 0);
	}
}

__attribute__((naked, noreturn)) void _start(void)
{
	__asm__("mov r0, sp\n\tbic sp, sp, #7\n\tb start_c");
}
