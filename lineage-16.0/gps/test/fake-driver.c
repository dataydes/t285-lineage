/* Stands in for the Samsung library: same structures, behaviour chosen by the file $MODO.
 * ok: satellites and a fix; crash: dies 1 s after start, only the first time; mudo: init never returns */
#include "../../hal-shims/bionic-mini.h"
#define LOG_TAG "fake"
#define EXPORT __attribute__((visibility("default")))
int androidGetTid(void);
int socket(int, int, int);
char *getenv(const char *);
struct sv { uint32_t size; int prn; float snr, el, az; int used; };
struct st { uint32_t size; int n; struct sv sv[32]; uint32_t eph, alm, use; };
struct loc { uint32_t size; uint16_t flags; double lat, lon, alt; float a, b, acc; int64_t t; };
static struct { uint32_t size; void (*loc)(struct loc *); void (*status)(void *); void (*sv)(struct st *);
  void (*nmea)(int64_t, const char *, int); void (*caps)(uint32_t); void (*lock)(void); void (*unlock)(void);
  pthread_t (*thread)(const char *, void (*)(void *), void *); void (*time)(void); } cb;
static volatile int on;
static char mode_file(void) { char c = 0; int f = open(getenv("MODO"), 0); if (f >= 0) { read(f, &c, 1); close(f); } return c; }
static void bad(void *x) { (void)x; LOGE("cell thread was started"); }
static void loop(void *x) {
  (void)x;
  for (int k = 0;; usleep(500000)) {
    if (!on) continue;
    static struct st s; static struct loc l;
    int prn[6] = {5, 33, 70, 103, 194, 203};
    s = (struct st){.size = sizeof s, .n = 6, .eph = 1 << 4, .use = 1 << 4};
    for (int i = 0; i < 6; i++) s.sv[i] = (struct sv){24, prn[i], 20.f + i, 45, 90, i < 3};
    cb.sv(&s); cb.nmea(123, "$GPGGA,a longer line,rest", 20); cb.nmea(123, "$GPGGA,rest", 6);
    if (++k == 2 && mode_file() == 'c') { int f = open(getenv("MODO"), O_WRONLY); write(f, "o", 1); close(f); LOGE("crash"); *(volatile int *)0 = 1; }
    if (k == 4) { l = (struct loc){.size = 56, .flags = 1, .lat = 1.5, .acc = 7}; cb.loc(&l); }
  }
}
static void status(uint16_t v) { uint32_t s[2] = {8, v}; cb.status(s); }
static int init(void *p) {
  memcpy(&cb, p, 40);
  if (cb.size != 40) return -1;
  if (socket(2, 1, 0) >= 0) LOGE("internet socket was allowed"); else LOGI("no internet");
  LOGI("init in thread %d", androidGetTid() > 0);
  while (mode_file() == 'm') usleep(100000);
  cb.caps(7); cb.thread("SCSCGnssCellInfoHandler", bad, 0); cb.thread("loop", loop, 0);
  return 0;
}
static int start(void) { on = 1; cb.lock(); status(3); status(1); return 0; }
static int stop(void) { on = 0; status(2); status(4); cb.unlock(); return 0; }
static void cleanup(void) {}
static int smode(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e) { LOGI("mode %u %u %u %u %u", a, b, c, d, e); return 0; }
static const struct { uint32_t size; void *f[9]; } iface = {40, {init, start, stop, cleanup, 0, 0, 0, smode, 0}};
static const void *get(void *d) { (void)d; return &iface; }
static struct { uint32_t tag, v; void *m; uint32_t r[12]; void *c, *get; } dev = {1, 0, 0, {0}, 0, (void *)get};
static int dopen(const void *m, const char *id, void **o) { (void)m; (void)id; *o = &dev; return 0; }
static void *meth[] = {(void *)dopen};
EXPORT struct { uint32_t tag, v; const char *id, *n, *a; void *m; uint32_t r[26]; } HMI = {0x48574d54, 1, "gps", "", "", meth, {0}};
