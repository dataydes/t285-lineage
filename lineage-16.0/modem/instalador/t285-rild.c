/*
 * Starts rild with /efs read-only for it alone, so the modem driver can never change the IMEI and
 * calibration files, while the rest of Android keeps /efs as it was (Bluetooth writes there).
 * If the protection fails, rild does not start.
 *
 * Static, no libc. usage: t285-rild <program> [arguments]
 */
static long sys5(long n, long a, long b, long c, long d, long e)
{
	register long r7 __asm__("r7") = n;
	register long r0 __asm__("r0") = a;
	register long r1 __asm__("r1") = b;
	register long r2 __asm__("r2") = c;
	register long r3 __asm__("r3") = d;
	register long r4 __asm__("r4") = e;

	__asm__ volatile("svc #0" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2), "r"(r3), "r"(r4) : "memory", "cc");
	return r0;
}
#define NR_exit 1
#define NR_write 4
#define NR_open 5
#define NR_execve 11
#define NR_mount 21
#define NR_access 33
#define NR_unshare 337
#define CLONE_NEWNS 0x20000
#define MS_RDONLY 1
#define MS_NOSUID 2
#define MS_NODEV 4
#define MS_REMOUNT 32
#define MS_NOATIME 1024
#define MS_BIND 4096
#define MS_REC 16384
#define MS_SLAVE (1 << 19)
#define EROFS 30
#define O_WRONLY 1
#define W_OK 2
#define O_CLOEXEC 02000000

static void die(const char *m, long n)
{
	long fd = sys5(NR_open, (long)"/dev/kmsg", O_WRONLY | O_CLOEXEC, 0, 0, 0);

	sys5(NR_write, fd, (long)m, n, 0, 0);
	sys5(NR_write, 2, (long)m, n, 0, 0);
	sys5(NR_exit, 1, 0, 0, 0, 0);
}
#define DIE(m) die("t285-rild: " m "\n", sizeof("t285-rild: " m "\n") - 1)

__attribute__((used)) void start(long *sp)
{
	long argc = sp[0];
	char **argv = (char **)(sp + 1), **envp = argv + argc + 1;

	if (argc < 2)
		DIE("no program");
	if (sys5(NR_unshare, CLONE_NEWNS, 0, 0, 0, 0))
		DIE("unshare failed");
	/* without this the read-only mount would reach every process */
	if (sys5(NR_mount, 0, (long)"/", 0, MS_REC | MS_SLAVE, 0))
		DIE("slave failed");
	if (sys5(NR_mount, (long)"/efs", (long)"/efs", 0, MS_BIND, 0))
		DIE("bind failed");
	if (sys5(NR_mount, 0, (long)"/efs", 0,
		 MS_REMOUNT | MS_BIND | MS_RDONLY | MS_NOSUID | MS_NODEV | MS_NOATIME, 0))
		DIE("remount failed");
	/* trust the result, not the return codes */
	if (sys5(NR_access, (long)"/efs", W_OK, 0, 0, 0) != -EROFS)
		DIE("/efs is still writable");
	sys5(NR_execve, (long)argv[1], (long)(argv + 1), (long)envp, 0, 0);
	DIE("exec failed");
}

__asm__(".globl _start\n_start:\n mov r0, sp\n bic sp, sp, #7\n bl start\n");
