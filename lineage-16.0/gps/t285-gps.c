/* GPS service for the SM-T285 (Samsung S5N6420 chip on /dev/ttyS3) on Android 9.
 *
 * Android 9 talks to GPS through the HIDL interface android.hardware.gnss@1.0. The protocol of the
 * chip is not public, so the Samsung library (gps.default.so, Android 5.1) still talks to it.
 * This program runs as two processes:
 *   - the service, always there, which offers the interface to Android and never blocks;
 *   - the driver, a child that loads the Samsung library. It exists only while the GPS is in use and
 *     for LINGER_S after that, because the library keeps spending CPU once it has been started. If it
 *     crashes, only the child is lost and the service starts another one.
 * What this file adds around that library:
 *   - androidGetTid, removed from Android 9 and still imported by the library;
 *   - loading the ICU of Android 9 before the old one the library brings;
 *   - its configuration files, which it looks for in /system/etc and this ROM keeps in /vendor/etc;
 *   - no internet: its download of orbit predictions is turned off;
 *   - the satellite list, which Samsung extended: 24 bytes per satellite instead of 20;
 *   - the bionic rules of the Android version the library was written for (API 22).
 * The symbols exported here are found before those of the system because the linker searches the main
 * executable first.
 *
 *   android.hardware.gnss@1.0-service              the service, started by init
 *   android.hardware.gnss@1.0-service --driver     the child; its socket is standard input
 *   android.hardware.gnss@1.0-service --teste 60   runs the driver for 60 s without Android and prints
 *                                                  what it does, never the position
 */
#include "../hal-shims/bionic-mini.h"

#define LOG_TAG "t285-gps"
#define EXPORT __attribute__((visibility("default")))
#ifndef DRIVER
#define DRIVER "/system/vendor/lib/hw/gps.default.so"
#endif
#define O_CREAT 0100
#define O_TRUNC 01000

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
int fork(void);
int execv(const char *, char *const[]);
int dup2(int, int);
int kill(int, int);
int waitpid(int, int *, int);
int prctl(int, ...);
ssize_t send(int, const void *, size_t, int);
ssize_t recv(int, void *, size_t, int);
#define SOCK_SEQPACKET 5
#define SOCK_CLOEXEC 02000000
#define MSG_NOSIGNAL 0x4000
#define SIGKILL 9
#define PR_SET_PDEATHSIG 1
int setvbuf(void *, char *, int, size_t);
extern void *stdout;
void android_set_application_target_sdk_version(uint32_t);
int pthread_detach(pthread_t);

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
#define ROM_CONFIG "/system/vendor/etc/gnss_cfg.xml"
#define OWN_CONFIG "/data/system/gps/t285-gnss_cfg.xml"
static const char *config = ROM_CONFIG;
static const char *moved(const char *p) {
  if (p && !strcmp(p, "/system/etc/gnss_cfg.xml")) return config;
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

/* No internet. The library downloads orbit predictions from a Samsung server over plain HTTP. The
 * configuration of the ROM is copied with that turned off: OperationMode 0 (downloaded and calculated
 * predictions) becomes 2 (only calculated). Any other attempt stops here and at the missing inet group. */
int *__errno(void);
EXPORT int socket(int domain, int type, int protocol) {
  static int (*real)(int, int, int);
  if (domain != AF_UNIX) { *__errno() = 13; return -1; } /* EACCES */
  if (!real) real = libc("socket");
  return real(domain, type, protocol);
}
static void make_config(void) {
  static const char key[] = "<OperationMode>";
  static char text[65536];
  int fd = open(ROM_CONFIG, O_CLOEXEC), found = 0;
  ssize_t n = 0, r;
  if (fd < 0) return;
  while (n < (ssize_t)sizeof text && (r = read(fd, text + n, sizeof text - (size_t)n)) > 0) n += r;
  close(fd);
  for (ssize_t i = 0; i + (ssize_t)sizeof key < n; i++)
    if (!strncmp(text + i, key, sizeof key - 1)) { text[i + (ssize_t)sizeof key - 1] = '2'; found++; }
  if (found != 1 || n == (ssize_t)sizeof text) { LOGW("unexpected configuration"); return; }
  fd = open(OWN_CONFIG, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
  if (fd < 0) { LOGW("could not write the configuration"); return; }
  r = write(fd, text, (size_t)n);
  close(fd);
  if (r == n) config = OWN_CONFIG;
}

/* ---- messages between the two processes ---- */
enum { MODE, START, STOP,                                                        /* to the driver */
       READY, STOPPED, LOCATION, STATUS, SATELLITES, NMEA, LOCK, UNLOCK, TIME }; /* to the service */
typedef struct {
  uint32_t type; int32_t n;
  union { uint32_t mode[5]; location loc; uint32_t status[2]; gnss_status sv;
          struct { int64_t time; char text[256]; } nmea; } u;
} message;
#define HEAD __builtin_offsetof(message, u)
static int send_message(int fd, const message *m, size_t payload) {
  return send(fd, m, HEAD + payload, MSG_NOSIGNAL) == (ssize_t)(HEAD + payload) ? 0 : -1;
}
static int send_plain(int fd, uint32_t type, int32_t n) {
  message m;
  m.type = type;
  m.n = n;
  return send_message(fd, &m, 0);
}
static int64_t now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

/* ==== the driver process ==== */
#define TO_SERVICE 0
static void d_location(location *l) {
  message m = {.type = LOCATION, .u.loc = *l};
  send_message(TO_SERVICE, &m, sizeof m.u.loc);
}
static void d_status(void *s) {
  message m = {.type = STATUS};
  memcpy(m.u.status, s, 8);
  send_message(TO_SERVICE, &m, 8);
}
static void d_nmea(int64_t time, const char *text, int n) {
  message m;
  if (n < 0 || n >= (int)sizeof m.u.nmea.text) return;
  m.type = NMEA;
  m.n = n;
  m.u.nmea.time = time;
  memcpy(m.u.nmea.text, text, (size_t)n);
  m.u.nmea.text[n] = 0; /* n does not count it, but Android refuses the text without it */
  send_message(TO_SERVICE, &m, 8 + (size_t)n + 1);
}
static void d_satellites(void *p) {
  const sam_status *in = p;
  message m;
  int n = 0;
  for (int i = 0; i < in->num_svs && i < 32; i++) {
    const struct sam_sv *s = &in->sv[i];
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
    m.u.sv.sv[n++] = (gnss_sv){sizeof(gnss_sv), (int16_t)id, (uint8_t)type, s->snr, s->elevation, s->azimuth, flags};
  }
  m.type = SATELLITES;
  m.u.sv.size = sizeof m.u.sv;
  m.u.sv.num_svs = n;
  send_message(TO_SERVICE, &m, 8 + (size_t)n * sizeof(gnss_sv));
}
static void d_capabilities(uint32_t c) { (void)c; }
static void d_lock(void) { send_plain(TO_SERVICE, LOCK, 0); }
static void d_unlock(void) { send_plain(TO_SERVICE, UNLOCK, 0); }
static void d_time(void) { send_plain(TO_SERVICE, TIME, 0); }
struct job { void (*f)(void *); void *arg; };
static void *job_run(void *p) {
  struct job j = *(struct job *)p;
  free(p);
  j.f(j.arg);
  return 0;
}
static void nothing(void *unused) { (void)unused; }
static pthread_t d_thread(const char *name, void (*f)(void *), void *arg) {
  struct job *j = malloc(sizeof *j);
  pthread_t id;
  if (!j) return 0;
  /* This one asks for a mobile data connection and the cell towers every 3 seconds, for ever, even
   * with the GPS off. It only serves assisted GPS over the modem. */
  *j = (struct job){strcmp(name, "SCSCGnssCellInfoHandler") ? f : nothing, arg};
  return pthread_create(&id, 0, job_run, j) ? 0 : id;
}
static const gps_interface *open_samsung(void) {
  gps_device *dev = 0;
  const gps_interface *g;
  const module *s;
  void *h;
  /* The ICU of Android 5.1 that comes with the driver calls itself libicuuc.so too. The ICU of
   * Android 9 has to be loaded first, or it would be linked to the old one and fail. */
  if (!dlopen("libicui18n.so", RTLD_NOW)) LOGW("%s", dlerror());
  h = dlopen(DRIVER, RTLD_NOW);
  if (!h) { LOGE("%s", dlerror()); return 0; }
  s = dlsym(h, "HMI");
  if (!s || s->m->open(s, "gps", (void **)&dev) || !dev || !(g = dev->get(dev)) || g->size != sizeof *g) {
    LOGE("unexpected driver");
    return 0;
  }
  return g;
}
static int driver(void) {
  static callbacks cb = {SAMSUNG_CALLBACKS, d_location, d_status, d_satellites, d_nmea, d_capabilities,
                         d_lock, d_unlock, d_thread, d_time, 0, 0};
  const gps_interface *g;
  message m;
  int r;
  prctl(PR_SET_PDEATHSIG, SIGKILL);
  make_config();
  if (!(g = open_samsung())) return 1;
  r = g->init(&cb);
  LOGI("init: %d", r);
  if (r || send_plain(TO_SERVICE, READY, 0)) return 1;
  while (recv(TO_SERVICE, &m, sizeof m, 0) > 0) {
    if (m.type == MODE) g->set_position_mode(m.u.mode[0], m.u.mode[1], m.u.mode[2], m.u.mode[3], m.u.mode[4]);
    if (m.type == START) { r = g->start(); LOGI("start: %d", r); if (r) return 1; }
    if (m.type == STOP) { r = g->stop(); LOGI("stop: %d", r); send_plain(TO_SERVICE, STOPPED, r); }
  }
  return 0;
}

/* ==== the service process ==== */
#ifndef LINGER_S
#define LINGER_S 30   /* the library takes 2 to 10 s to start, so keep it for a while between uses */
#endif
#ifndef READY_S
#define READY_S 120   /* without an answer from the chip the library would repeat its question for ever */
#endif
#define MAX_FAILURES 5
static const callbacks *android_cb;
static pthread_mutex_t lock;
static int wanted, mode_changed, wake[2] = {-1, -1};
static uint32_t mode[5] = {0, 0, 1000, 0, 0};

static void chip_reset(const char *value) { /* active low. GPS_PWR_EN only wakes the chip up */
  int fd = open("/sys/class/sec/gps/GPS_RESET/value", O_WRONLY | O_CLOEXEC);
  if (fd < 0) return;
  write(fd, value, 1);
  close(fd);
}
static int spawn(int *sock) {
  static char *const args[] = {(char *)"t285-gps", (char *)"--driver", 0};
  int s[2], pid;
  if (socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0, s)) return -1;
  chip_reset("1");
  pid = fork();
  if (!pid) { dup2(s[1], 0); execv("/proc/self/exe", args); _exit(127); }
  close(s[1]);
  if (pid < 0) { close(s[0]); return -1; }
  *sock = s[0];
  return pid;
}
static void deliver(const message *m, int *locked) {
  switch (m->type) {
    case LOCATION: { location l = m->u.loc; android_cb->location_cb(&l); break; }
    case STATUS: { uint32_t s[2] = {m->u.status[0], m->u.status[1]}; android_cb->status_cb(s); break; }
    case SATELLITES: { static gnss_status s; s = m->u.sv; android_cb->gnss_sv_status_cb(&s); break; }
    case NMEA: android_cb->nmea_cb(m->u.nmea.time, m->u.nmea.text, m->n); break;
    case LOCK: if (!*locked) android_cb->acquire_wakelock_cb(); *locked = 1; break;
    case UNLOCK: if (*locked) android_cb->release_wakelock_cb(); *locked = 0; break;
    case TIME: android_cb->request_utc_time_cb(); break;
  }
}
static void *manager(void *unused) {
  int pid = 0, sock = -1, ready = 0, started = 0, stopped = 1, failures = 0, locked = 0;
  int64_t born = 0, idle = 0, retry = 0;
  (void)unused;
  for (;;) {
    int64_t t = now(), until = -1;
    int want, changed, dead = 0;
    message m;
    pthread_mutex_lock(&lock);
    want = wanted;
    changed = mode_changed;
    mode_changed = 0;
    memcpy(m.u.mode, mode, sizeof mode);
    pthread_mutex_unlock(&lock);
    m.type = MODE;
    m.n = 0;
    if (!want) failures = 0;
    if (want && !pid && failures < MAX_FAILURES) {
      if (t < retry) until = retry;
      else if ((pid = spawn(&sock)) > 0) { born = t; ready = started = 0; stopped = 1; }
      else { pid = 0; failures++; until = retry = t + 2000; }
    }
    if (pid && want && (changed || !started)) send_message(sock, &m, sizeof m.u.mode);
    if (pid && want && !started) { send_plain(sock, START, 0); started = 1; stopped = 0; }
    if (pid && !want && started) { send_plain(sock, STOP, 0); started = 0; idle = t; }
    if (pid && !ready) until = born + READY_S * 1000;
    if (pid && !started && (until < 0 || until > idle + LINGER_S * 1000)) until = idle + LINGER_S * 1000;
    if (pid && until >= 0 && t >= until) {
      if (started) { LOGE("no answer from the chip in %d s", READY_S); failures = MAX_FAILURES; }
      dead = 1;
    }
    if (!dead) {
      struct pollfd p[2] = {{wake[0], POLLIN, 0}, {sock, POLLIN, 0}};
      poll(p, pid ? 2 : 1, until < 0 ? -1 : until > t ? (int)(until - t) : 0);
      if (p[0].revents) { char c[16]; read(wake[0], c, sizeof c); }
      if (pid && p[1].revents) {
        ssize_t n = recv(sock, &m, sizeof m, 0);
        if (n < (ssize_t)HEAD) { LOGE("the driver process ended"); dead = 1; failures += started; }
        else if (m.type == READY) ready = 1;
        else if (m.type == STOPPED) stopped = !started;
        else {
          if (m.type == SATELLITES || m.type == LOCATION) failures = 0;
          deliver(&m, &locked);
        }
      }
    }
    if (dead) {
      kill(pid, SIGKILL);
      waitpid(pid, 0, 0);
      close(sock);
      if (!stopped) chip_reset("0"); /* it did not say good night: hold the chip in reset */
      LOGI("driver process closed%s", stopped ? "" : ", chip held in reset");
      if (locked) android_cb->release_wakelock_cb();
      pid = started = locked = 0;
      sock = -1;
      retry = now() + 2000;
    }
  }
  return 0;
}
static void set_wanted(int w) {
  pthread_mutex_lock(&lock);
  wanted = w;
  pthread_mutex_unlock(&lock);
  write(wake[1], "", 1);
}
#define CAN_SCHEDULE 1 /* fixes at an interval. The library also announces assisted GPS, which is left out */
/* Android calls init at boot and again after every cleanup, for example when location is turned off and on */
static int s_init(callbacks *cb) {
  pthread_t t;
  android_cb = cb;
  if (wake[0] < 0) {
    if (pipe(wake) || fcntl(wake[1], F_SETFL, O_NONBLOCK) || pthread_create(&t, 0, manager, 0)) return -1;
    fcntl(wake[0], 2 /* F_SETFD */, 1);
    fcntl(wake[1], 2, 1);
    pthread_detach(t);
  }
  cb->capabilities_cb(CAN_SCHEDULE);
  return 0;
}
static int s_start(void) { if (wake[0] < 0) return -1; set_wanted(1); return 0; }
static int s_stop(void) { if (wake[0] >= 0) set_wanted(0); return 0; }
static void s_cleanup(void) { s_stop(); }
static int s_mode(uint32_t kind, uint32_t recurrence, uint32_t interval, uint32_t accuracy, uint32_t time) {
  (void)kind; /* always standalone, the mode tested on the tablet: assisted GPS needs mobile data */
  pthread_mutex_lock(&lock);
  mode[0] = 0; mode[1] = recurrence; mode[2] = interval; mode[3] = accuracy; mode[4] = time;
  mode_changed = 1;
  pthread_mutex_unlock(&lock);
  if (wake[0] >= 0) write(wake[1], "", 1);
  return 0;
}
/* The Samsung library ignores the time and position hints. Clearing its saved data is not offered. */
static int s_time(int64_t a, int64_t b, int c) { (void)a; (void)b; (void)c; return 0; }
__attribute__((pcs("aapcs"))) static int s_location(double a, double b, float c) { (void)a; (void)b; (void)c; return 0; }
static void s_delete(uint16_t flags) { (void)flags; }
static const void *s_extension(const char *name) { (void)name; return 0; }

static const gps_interface service_interface = {sizeof(gps_interface), s_init, s_start, s_stop, s_cleanup,
                                                s_time, s_location, s_delete, s_mode, s_extension};
static const gps_interface *get_interface(void *dev) { (void)dev; return &service_interface; }
static module mod;
static int open_device(const void *m, const char *id, void **out) {
  static gps_device dev = {.tag = 0x48574454, .module = &mod, .get = get_interface};
  (void)m; (void)id;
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
static volatile int n_nmea, n_unterminated, n_sv, n_fix, best_accuracy = 1 << 30;
static int64_t t0;
static int secs(void) { return (int)((now() - t0) / 1000); }
static void t_location(location *l) {
  if (!(l->flags & 1)) return;
  if (!n_fix++) printf("%3d s: POSICAO OBTIDA (nao mostrada), precisao %d m\n", secs(), (int)l->accuracy);
  if ((int)l->accuracy < best_accuracy) best_accuracy = (int)l->accuracy;
}
static void t_status(void *s) { printf("%3d s: estado do motor %d\n", secs(), ((uint16_t *)s)[2]); }
static void t_nmea(int64_t t, const char *s, int n) { (void)t; n_nmea++; if (s[n]) n_unterminated++; }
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
static int teste(int seconds) {
  static callbacks cb = {sizeof cb, t_location, t_status, 0, t_nmea, t_caps, t_none, t_none, 0,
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
  usleep((LINGER_S + 10) * 1000000); /* the script measures the idle cost and the end of the driver here */
  g->cleanup(); /* what Android does when location is turned off and on again */
  r |= g->init(&cb);
  g->set_position_mode(0, 0, 1000, 0, 0);
  r |= g->start(); printf("%3d s: segundo start = %d\n", secs(), r);
  usleep(20000000);
  r |= g->stop(); printf("%3d s: segundo stop = %d\n", secs(), r);
  usleep(4000000);
  g->cleanup();
  printf("fim: nmea=%d listas_de_satelites=%d posicoes=%d", n_nmea, n_sv, n_fix);
  if (n_fix) printf(" melhor_precisao=%dm", best_accuracy);
  if (n_unterminated) printf(" NMEA_SEM_ZERO_NO_FIM=%d", n_unterminated);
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
  if (!getuid()) { /* started by hand as root: same user and groups as in the .rc */
    static const unsigned groups[] = {1000, 3010}; /* system, wakelock */
    if (setgroups(2, groups) || setgid(1000) || setuid(1000)) return 1;
  }
  if (argc == 2 && !strcmp(argv[1], "--driver")) _exit(driver());
  if (argc == 3 && !strcmp(argv[1], "--teste")) exit(teste(atoi(argv[2])));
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
