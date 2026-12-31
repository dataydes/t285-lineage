/* GPS service for the SM-T285 (Samsung S5N6420 chip on /dev/ttyS3) on Android 9.
 *
 * Android 9 talks to GPS through the HIDL interface android.hardware.gnss@1.0. This program offers
 * that interface in its own process, so a crash here cannot take system_server down. The protocol of
 * the chip is not public, so the Samsung library (gps.default.so, Android 5.1) still talks to it.
 * What this file adds around that library:
 *   - androidGetTid, removed from Android 9 and still imported by the library;
 *   - loading the ICU of Android 9 before the old one the library brings;
 *   - its configuration files, which it looks for in /system/etc and this ROM keeps in /vendor/etc;
 *   - the satellite list, which Samsung extended: 24 bytes per satellite instead of 20;
 *   - the bionic rules of the Android version the library was written for (API 22).
 * The symbols exported here are found before those of the system because the linker searches the main
 * executable first.
 *
 *   android.hardware.gnss@1.0-service              the service, started by init
 *   android.hardware.gnss@1.0-service --teste 60   runs the driver for 60 s without Android and prints
 *                                                  what it does, never the position
 */
#include "../hal-shims/bionic-mini.h"

#define LOG_TAG "t285-gps"
#define EXPORT __attribute__((visibility("default")))
#define DRIVER "/system/vendor/lib/hw/gps.default.so"
#define O_CREAT 0100

int gettid(void);
unsigned getuid(void);
int setuid(unsigned);
int setgid(unsigned);
int setgroups(int, const unsigned *);
int strcmp(const char *, const char *);
int strncmp(const char *, const char *, size_t);
size_t strlen(const char *);
int printf(const char *, ...) __attribute__((format(printf, 1, 2)));
void exit(int) __attribute__((noreturn));
void _exit(int) __attribute__((noreturn));
int setvbuf(void *, char *, int, size_t);
extern void *stdout;
void android_set_application_target_sdk_version(uint32_t);
int pthread_detach(pthread_t);
typedef struct { int32_t priv[1]; } pthread_cond_t; /* zero is a valid initial value */
int pthread_cond_wait(pthread_cond_t *, pthread_mutex_t *);
int pthread_cond_signal(pthread_cond_t *);

/* ---- hardware/gps.h, only what is used ---- */
typedef struct { uint32_t size; int num_svs;
  struct sam_sv { uint32_t size; int prn; float snr, elevation, azimuth; int used; } sv[32];
  uint32_t ephemeris, almanac, used_in_fix; } sam_status;
_Static_assert(sizeof(sam_status) == 0x314, "size used by the Samsung library");
typedef struct { uint32_t size; int16_t svid; uint8_t constellation; float cn0, elevation, azimuth;
  uint8_t flags; } gnss_sv;
typedef struct { uint32_t size; int num_svs; gnss_sv sv[64]; } gnss_status;
_Static_assert(sizeof(gnss_sv) == 24 && sizeof(gnss_status) == 8 + 64 * 24, "GnssSvStatus");
typedef struct { uint32_t size; uint16_t flags; double lat, lon, alt; float speed, bearing, accuracy;
  int64_t time; } location;
_Static_assert(sizeof(location) == 56, "GpsLocation");
typedef struct {
  uint32_t size;
  void (*location_cb)(location *);
  void (*status_cb)(void *);
  void (*sv_status_cb)(void *);
  void (*nmea_cb)(int64_t, const char *, int);
  void (*capabilities_cb)(uint32_t);
  void (*acquire_wakelock_cb)(void);
  void (*release_wakelock_cb)(void);
  pthread_t (*create_thread_cb)(const char *, void (*)(void *), void *);
  void (*request_utc_time_cb)(void);
  /* the Samsung library stops here, at 40 bytes */
  void (*system_info_cb)(const void *);
  void (*gnss_sv_status_cb)(gnss_status *);
} callbacks;
#define SAMSUNG_CALLBACKS 40
_Static_assert(__builtin_offsetof(callbacks, system_info_cb) == SAMSUNG_CALLBACKS, "GpsCallbacks");
typedef struct {
  uint32_t size;
  int (*init)(callbacks *);
  int (*start)(void);
  int (*stop)(void);
  void (*cleanup)(void);
  int (*inject_time)(int64_t, int64_t, int);
  int (*inject_location)(double, double, float) __attribute__((pcs("aapcs")));
  void (*delete_aiding)(uint16_t);
  int (*set_position_mode)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
  const void *(*get_extension)(const char *);
} gps_interface;
typedef struct { uint32_t tag, version; void *module; uint32_t reserved[12]; void *close;
  const gps_interface *(*get)(void *); } gps_device;
_Static_assert(__builtin_offsetof(gps_device, get) == 64, "gps_device_t");
typedef struct { int (*open)(const void *, const char *, void **); } methods;
typedef struct { uint32_t tag; uint16_t major, minor; const char *id, *name, *author; methods *m;
  void *dso; uint32_t reserved[25]; } module;
_Static_assert(sizeof(module) == 128, "hw_module_t");

/* ---- what Android 9 no longer gives the library ---- */
EXPORT int androidGetTid(void) { return gettid(); }

static void *libc(const char *name) {
  void *h = dlopen("libc.so", RTLD_NOW);
  return h ? dlsym(h, name) : 0;
}
static const char *moved(const char *p) {
  if (p && !strcmp(p, "/system/etc/gnss_cfg.xml")) return "/system/vendor/etc/gnss_cfg.xml";
  if (p && !strcmp(p, "/system/etc/HARRIER_ASIC_PATCH.bin")) return "/system/vendor/etc/HARRIER_ASIC_PATCH.bin";
  if (p && !strcmp(p, "/system/etc/ca.pem")) return "/system/vendor/etc/ca.pem";
  return p;
}
static void *(*real_fopen)(const char *, const char *);
static int (*real_open)(const char *, int, ...);
static int (*real_stat)(const char *, void *);
EXPORT int stat(const char *p, void *st) {
  if (!real_stat) real_stat = libc("stat");
  return real_stat(moved(p), st);
}
EXPORT void *fopen(const char *p, const char *mode) {
  if (!real_fopen) real_fopen = libc("fopen");
  return real_fopen(moved(p), mode);
}
EXPORT int open(const char *p, int flags, ...) {
  int mode = 0;
  if (flags & O_CREAT) { va_list a; va_start(a, flags); mode = va_arg(a, int); va_end(a); }
  if (!real_open) real_open = libc("open");
  return real_open(moved(p), flags, mode);
}

/* ---- satellite list ---- */
static const callbacks *android_cb;
static void sv_status(void *p) {
  static gnss_status out; /* the library reports from a single thread */
  const sam_status *in = p;
  int n = 0;
  if (!in || !android_cb->gnss_sv_status_cb) return;
  for (int i = 0; i < in->num_svs && i < 32; i++) {
    const struct sam_sv *s = &in->sv[i];
    gnss_sv *o = &out.sv[n];
    int id = s->prn, type;
    uint8_t flags = 0;
    if (id >= 1 && id <= 32) {
      type = 1; /* GPS: the only one with masks */
      if (in->ephemeris >> (id - 1) & 1) flags |= 1;
      if (in->almanac >> (id - 1) & 1) flags |= 2;
    }
    else if (id >= 33 && id <= 64) { type = 2; id += 87; }     /* SBAS */
    else if (id >= 65 && id <= 88) { type = 3; id -= 64; }     /* GLONASS */
    else if (id >= 101 && id <= 151) { type = 6; id -= 100; }  /* Galileo */
    else if (id >= 193 && id <= 200) type = 4;                 /* QZSS */
    else if (id >= 201 && id <= 238) { type = 5; id -= 200; }  /* BeiDou */
    else continue;
    if (s->used) flags |= 4;
    *o = (gnss_sv){sizeof *o, (int16_t)id, (uint8_t)type, s->snr, s->elevation, s->azimuth, flags};
    n++;
  }
  out.size = sizeof out;
  out.num_svs = n;
  android_cb->gnss_sv_status_cb(&out);
}

/* ---- the module the Android HAL opens, around the Samsung one ---- */
static const gps_interface *samsung;
static gps_interface wrapped;

/* The library waits for the chip inside init, start and stop, and Android calls them from
 * system_server. A silent chip must not hold system_server, so one thread makes the calls, in order,
 * and Android waits WAIT_MS at most. An answer that comes later only goes to the log. */
#define WAIT_MS 3000
enum { INIT, MODE, START, STOP };
static const char *const op_names[] = {"init", "set_position_mode", "start", "stop"};
static struct op { int what, result; uint32_t a[5]; } ops[16];
static unsigned posted, finished;
static pthread_mutex_t ops_lock;
static pthread_cond_t ops_new;
static callbacks legacy;
static volatile enum { NEW, WAITING, READY, FAILED } state;

static int run(const struct op *o) {
  static int running;
  int r = -1;
  if (o->what == INIT) r = samsung->init(&legacy), state = r ? FAILED : READY;
  if (state != READY) return r;
  switch (o->what) {
    case MODE: return samsung->set_position_mode(o->a[0], o->a[1], o->a[2], o->a[3], o->a[4]);
    case START: r = running ? 0 : samsung->start(); running = !r; break;
    case STOP: r = running ? samsung->stop() : 0; running = 0; break;
  }
  return r;
}
static void *worker(void *unused) {
  (void)unused;
  for (;;) {
    struct op o;
    pthread_mutex_lock(&ops_lock);
    while (finished == posted) pthread_cond_wait(&ops_new, &ops_lock);
    o = ops[finished % 16];
    pthread_mutex_unlock(&ops_lock);
    o.result = run(&o);
    LOGI("%s: %d", op_names[o.what], o.result);
    pthread_mutex_lock(&ops_lock);
    ops[finished % 16].result = o.result;
    finished++;
    pthread_mutex_unlock(&ops_lock);
  }
  return 0;
}
static struct op mode_op = {.what = MODE, .a = {0, 0, 1000, 0, 0}};
/* returns the number of the call, or -1 */
static int post(struct op o) {
  static int started;
  int mine = -1;
  pthread_mutex_lock(&ops_lock);
  if (!started) {
    pthread_t t;
    started = !pthread_create(&t, 0, worker, 0);
    if (started) pthread_detach(t);
  }
  if (started && posted - finished < 15) {
    mine = (int)(posted & 0x7fffffff);
    ops[posted % 16] = o;
    posted++;
    pthread_cond_signal(&ops_new);
  }
  pthread_mutex_unlock(&ops_lock);
  if (mine < 0) LOGE("%s dropped: the driver is stuck", op_names[o.what]);
  return mine;
}
static int call(struct op o) {
  int r = -1, mine = post(o);
  if (mine < 0) return -1;
  for (int i = 0; i < WAIT_MS / 10; i++) {
    int done;
    pthread_mutex_lock(&ops_lock);
    done = (int)(finished - (unsigned)mine) > 0;
    if (done) r = ops[(unsigned)mine % 16].result;
    pthread_mutex_unlock(&ops_lock);
    if (done) return r;
    usleep(10000);
  }
  LOGW("%s is still waiting for the chip", op_names[o.what]);
  return 0;
}
/* Without an answer from the chip the library repeats its first question for ever. Give up instead. */
#define GIVE_UP_S 120
static void *give_up(void *unused) {
  int fd;
  (void)unused;
  usleep(GIVE_UP_S * 1000000u);
  if (state != WAITING) return 0;
  LOGE("no answer from the chip in %d s: holding it in reset", GIVE_UP_S);
  /* GPS_PWR_EN is not a power switch: a pulse on it wakes the chip up. Reset is active low. */
  fd = open("/sys/class/sec/gps/GPS_RESET/value", O_WRONLY);
  if (fd >= 0) { write(fd, "0", 1); close(fd); }
  _exit(1);
}
/* This thread asks for a mobile data connection and the cell towers every 3 seconds, for ever, even
 * with the GPS off. It only serves assisted GPS over the modem. */
static void nothing(void *unused) { (void)unused; }
static pthread_t create_thread(const char *name, void (*start)(void *), void *arg) {
  if (!strcmp(name, "SCSCGnssCellInfoHandler")) start = nothing;
  return android_cb->create_thread_cb(name, start, arg);
}
static void capabilities(uint32_t c) { (void)c; }
#define CAN_SCHEDULE 1 /* fixes at an interval. The library also announces assisted GPS, which is left out */

/* Android calls init at boot and again after every cleanup, for example when location is turned off
 * and on. The library itself is only started with the first real use, so that a tablet that does not
 * use the GPS spends nothing on it. The callbacks never change. */
static int gps_init(callbacks *cb) {
  android_cb = cb;
  cb->capabilities_cb(CAN_SCHEDULE);
  return 0;
}
static int gps_start(void) {
  pthread_t t;
  if (!android_cb) return -1;
  if (state == NEW || state == FAILED) {
    memcpy(&legacy, android_cb, SAMSUNG_CALLBACKS);
    legacy.size = SAMSUNG_CALLBACKS;
    legacy.sv_status_cb = sv_status;
    legacy.create_thread_cb = create_thread;
    legacy.capabilities_cb = capabilities;
    state = WAITING;
    if (!pthread_create(&t, 0, give_up, 0)) pthread_detach(t);
    post((struct op){.what = INIT});
    post(mode_op);
  }
  return call((struct op){.what = START});
}
static int gps_stop(void) { return state == NEW ? 0 : call((struct op){.what = STOP}); }
static void gps_cleanup(void) { gps_stop(); }
static int gps_mode(uint32_t mode, uint32_t recurrence, uint32_t interval, uint32_t accuracy, uint32_t time) {
  /* Always standalone, the mode tested on the tablet: assisted GPS (SUPL) needs mobile data. */
  mode = 0;
  mode_op = (struct op){.what = MODE, .a = {mode, recurrence, interval, accuracy, time}};
  return state == NEW ? 0 : call(mode_op);
}

/* assisted GPS, geofences and the rest expect a library that is already running */
static const void *no_extension(const char *name) { (void)name; return 0; }

static gps_device *samsung_dev;
static const gps_interface *get_interface(void *dev) {
  (void)dev;
  samsung = samsung_dev->get(samsung_dev);
  if (!samsung || samsung->size != sizeof *samsung) { LOGE("unexpected driver interface"); return 0; }
  wrapped = *samsung; /* time and position hints do nothing in it */
  wrapped.init = gps_init;
  wrapped.start = gps_start;
  wrapped.stop = gps_stop;
  wrapped.cleanup = gps_cleanup;
  wrapped.set_position_mode = gps_mode;
  wrapped.get_extension = no_extension;
  return &wrapped;
}
static module mod;
static int open_device(const void *m, const char *id, void **out) {
  static gps_device dev;
  const module *s;
  void *h;
  (void)m;
  /* The ICU of Android 5.1 that comes with the driver calls itself libicuuc.so too. The ICU of
   * Android 9 has to be loaded first, or it would be linked to the old one and fail. */
  if (!dlopen("libicui18n.so", RTLD_NOW)) LOGW("%s", dlerror());
  h = dlopen(DRIVER, RTLD_NOW);
  if (!h) { LOGE("%s", dlerror()); return -22; }
  s = dlsym(h, "HMI");
  if (!s || s->m->open(s, id, (void **)&samsung_dev) || !samsung_dev) { LOGE("driver did not open"); return -22; }
  dev = (gps_device){.tag = 0x48574454, .module = &mod, .get = get_interface};
  *out = &dev;
  return 0;
}
static methods mod_methods = {open_device};
static module mod = {.tag = 0x48574d54, .major = 1, .id = "gps", .name = "GNSS SM-T285",
                     .author = "dataydes", .m = &mod_methods};
/* called by android.hardware.gnss@1.0-impl.so */
EXPORT int hw_get_module(const char *id, const module **out) {
  if (strcmp(id, "gps")) return -2;
  *out = &mod;
  return 0;
}

/* ---- --teste ---- */
static volatile int n_nmea, n_sv, n_fix, best_accuracy = 1 << 30;
static int64_t t0;
static int64_t now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000LL + t.tv_nsec / 1000000; }
static int secs(void) { return (int)((now() - t0) / 1000); }
static void t_location(location *l) {
  if (!(l->flags & 1)) return;
  if (!n_fix++) printf("%3d s: POSICAO OBTIDA (nao mostrada), precisao %d m\n", secs(), (int)l->accuracy);
  if ((int)l->accuracy < best_accuracy) best_accuracy = (int)l->accuracy;
}
static void t_status(void *s) { printf("%3d s: estado do motor %d\n", secs(), ((uint16_t *)s)[2]); }
static void t_nmea(int64_t t, const char *s, int n) { (void)t; (void)s; (void)n; n_nmea++; }
static void t_caps(uint32_t c) { printf("%3d s: recursos 0x%x\n", secs(), c); }
static void t_none(void) {}
static void t_sv(gnss_status *s) {
  static const char *const names[] = {"?", "GPS", "SBAS", "GLONASS", "QZSS", "BeiDou", "Galileo"};
  static int last = -100;
  n_sv++;
  if (secs() - last < 5) return;
  last = secs();
  printf("%3d s: %d satelites:", secs(), s->num_svs);
  for (int i = 0; i < s->num_svs; i++)
    printf(" %s=%d%s", names[s->sv[i].constellation], (int)s->sv[i].cn0, s->sv[i].flags & 4 ? "*" : "");
  printf("\n");
}
struct th { void (*f)(void *); void *a; };
static void *th_run(void *p) { struct th t = *(struct th *)p; free(p); t.f(t.a); return 0; }
static pthread_t t_thread(const char *n, void (*f)(void *), void *a) {
  struct th *t = malloc(sizeof *t); pthread_t id = 0;
  t->f = f; t->a = a;
  printf("%3d s: thread %s\n", secs(), n);
  return pthread_create(&id, 0, th_run, t) ? 0 : id;
}
static int teste(int seconds) {
  static callbacks cb = {sizeof cb, t_location, t_status, 0, t_nmea, t_caps, t_none, t_none, t_thread,
                         t_none, 0, t_sv};
  const module *m; gps_device *d; const gps_interface *g;
  int r;
  setvbuf(stdout, 0, 2, 0);
  t0 = now();
  if (hw_get_module("gps", &m) || m->m->open(m, "gps", (void **)&d) || !(g = d->get(d))) {
    printf("o driver nao abriu; veja o logcat (t285-gps)\n"); return 1;
  }
  printf("driver aberto\n");
  r = g->init(&cb); printf("%3d s: init = %d\n", secs(), r);
  if (r) return 1;
  g->set_position_mode(0, 0, 1000, 0, 0); /* standalone, once per second */
  r = g->start(); printf("%3d s: start = %d\n", secs(), r);
  while (!r && secs() < seconds) usleep(200000);
  r |= g->stop(); printf("%3d s: stop = %d\n", secs(), r);
  usleep(20000000); /* the script measures the idle cost here */
  /* what Android does when location is turned off and on again */
  g->cleanup();
  r |= g->init(&cb);
  g->set_position_mode(0, 0, 1000, 0, 0);
  r |= g->start(); printf("%3d s: segundo start = %d\n", secs(), r);
  usleep(20000000);
  r |= g->stop(); printf("%3d s: segundo stop = %d\n", secs(), r);
  usleep(3000000);
  g->cleanup();
  printf("fim: nmea=%d listas_de_satelites=%d posicoes=%d", n_nmea, n_sv, n_fix);
  if (n_fix) printf(" melhor_precisao=%dm", best_accuracy);
  printf("\n");
  return r != 0;
}

/* ---- the HIDL service: LineageOS's defaultPassthroughServiceImplementation<IGnss>() by hand ---- */
typedef struct { char b[12]; } string; /* libc++ short string: length * 2, then the text */
#define SYM(n) __asm__(n)
#define STR "NSt3__112basic_stringIcNS4_11char_traitsIcEENS4_9allocatorIcEEEE"
void gnss_get(void **out, const string *, int stub)
    SYM("_ZN7android8hardware4gnss4V1_05IGnss10getServiceERK" STR "b");
int gnss_register(void *, const string *) SYM("_ZN7android8hardware4gnss4V1_05IGnss17registerAsServiceERK" STR);
void rpc_configure(size_t, int) SYM("_ZN7android8hardware22configureRpcThreadpoolEjb");
void rpc_join(void) SYM("_ZN7android8hardware17joinRpcThreadpoolEv");

int main(int argc, char **argv) {
  static const string name = {{7 * 2, 'd', 'e', 'f', 'a', 'u', 'l', 't'}};
  void *service = 0;
  android_set_application_target_sdk_version(22);
  if (argc == 3 && !strcmp(argv[1], "--teste")) exit(teste(atoi(argv[2])));
  if (!getuid()) { /* started by hand as root: same user and groups as in the .rc */
    static const unsigned groups[] = {1000, 3003, 3010}; /* system, inet, wakelock */
    if (setgroups(3, groups) || setgid(1000) || setuid(1000)) return 1;
  }
  rpc_configure(1, 1);
  gnss_get(&service, &name, 1);
  if (!service) { LOGE("the driver is not available"); return 1; }
  if (gnss_register(service, &name)) { LOGE("could not register the service"); return 1; }
  LOGI("ready");
  rpc_join();
  return 1;
}

/* start-up code: no NDK crtbegin here */
typedef void (*fn_t)(void);
struct structors { fn_t *a, *b, *c; };
void __libc_init(void *, void (*)(void), int (*)(int, char **), const struct structors *);
__attribute__((used)) static void start_c(void *sp) {
  static fn_t none[] = {(fn_t)-1, 0};
  static const struct structors s = {none, none, none};
  __libc_init(sp, 0, main, &s);
}
__attribute__((naked, visibility("default"))) void _start(void) { __asm__("mov r0, sp\n bl start_c\n"); }
