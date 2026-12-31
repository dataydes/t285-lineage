/*
 * camera.sc8830.so shim: makes video recording work on Android 9 (SM-T285).
 *
 * The Samsung/Spreadtrum camera HAL is kept, renamed to camera.sc8830-sprd.so.
 * It can only hand over video frames as "metadata" (a small record with the
 * address of the picture), which only Samsung's own hardware encoder
 * understands. Android 9 uses its software H.264 encoder here, which needs the
 * picture itself, so the recording stopped with "start failed".
 *
 * The shim tells Android that metadata is not supported, lets the original HAL
 * go on producing it, and turns every record into a real NV12 picture of the
 * size being recorded. Preview, photos and everything else go straight to the
 * original HAL.
 */
#define LOG_TAG "t285_camera"
#include "bionic-mini.h"

#ifndef ORIG_LIB
#define ORIG_LIB "/system/vendor/lib/hw/camera.sc8830-sprd.so"
#endif

#define INVALID_OPERATION (-38)
#define NO_MEMORY (-12)
#define MSG_VIDEO_FRAME 0x20
#define META_SIZE 28 /* type, y_phy, y_vir, width, height, trim_x, trim_y */
#define SLOTS 8      /* the original HAL cycles through 8 records */
#define MAX_W 1920
#define MAX_H 1088

typedef struct camera_memory {
  void *data;
  size_t size;
  void *handle;
  void (*release)(struct camera_memory *);
} camera_memory_t;

typedef void (*notify_cb)(int32_t, int32_t, int32_t, void *);
typedef void (*data_cb)(int32_t, const camera_memory_t *, unsigned, void *, void *);
typedef void (*data_ts_cb)(int64_t, int32_t, const camera_memory_t *, unsigned, void *);
typedef camera_memory_t *(*get_memory_cb)(int, size_t, unsigned, void *);

struct camera_device;
typedef struct preview_ops {
  int (*dequeue_buffer)(struct preview_ops *, void **, int *);
  int (*enqueue_buffer)(struct preview_ops *, void *);
  int (*cancel_buffer)(struct preview_ops *, void *);
  int (*set_buffer_count)(struct preview_ops *, int);
  int (*set_buffers_geometry)(struct preview_ops *, int, int, int);
  int (*set_crop)(struct preview_ops *, int, int, int, int);
  int (*set_usage)(struct preview_ops *, int);
  int (*set_swap_interval)(struct preview_ops *, int);
  int (*get_min_undequeued_buffer_count)(const struct preview_ops *, int *);
  int (*lock_buffer)(struct preview_ops *, void *);
  int (*set_timestamp)(struct preview_ops *, int64_t);
} preview_ops_t;
typedef struct {
  int (*set_preview_window)(struct camera_device *, void *);
  void (*set_callbacks)(struct camera_device *, notify_cb, data_cb, data_ts_cb,
                        get_memory_cb, void *);
  void *other1[6]; /* enable_msg_type .. preview_enabled */
  int (*store_meta_data_in_buffers)(struct camera_device *, int);
  int (*start_recording)(struct camera_device *);
  void *other2[2]; /* stop_recording, recording_enabled */
  void (*release_recording_frame)(struct camera_device *, const void *);
  void *other3[5]; /* auto_focus .. set_parameters */
  char *(*get_parameters)(struct camera_device *);
  void (*put_parameters)(struct camera_device *, char *);
  void *send_command;
  void (*release)(struct camera_device *);
  void *dump;
} camera_ops_t;
_Static_assert(sizeof(camera_ops_t) == 23 * 4, "camera_device_ops_t");

typedef struct {
  uint32_t tag;
  uint16_t api_version, hal_version;
  const char *id, *name, *author;
  const struct hw_module_methods *methods;
  void *dso;
  uint32_t reserved[25];
} hw_module_t;

struct hw_module_methods {
  int (*open)(const hw_module_t *, const char *, struct camera_device **);
};

typedef struct camera_device {
  uint32_t tag, version;
  hw_module_t *module;
  uint32_t reserved[12];
  int (*close)(struct camera_device *);
  const camera_ops_t *ops;
  void *priv;
} camera_device_t;
_Static_assert(offsetof(camera_device_t, ops) == 64, "camera_device_t");

typedef struct {
  hw_module_t common;
  int (*get_number_of_cameras)(void);
  int (*get_camera_info)(int, void *);
  uint32_t reserved[10];
} camera_module_t;
_Static_assert(sizeof(camera_module_t) == 176, "camera_module_t");

static camera_module_t *orig;
static const camera_ops_t *oops; /* the original operations */
static camera_ops_t ops;
static int (*oclose)(struct camera_device *);
static pthread_mutex_t lock;

/* The HAL runs one camera at a time, so one set of state is enough. */
static data_ts_cb fw_timestamp;
static get_memory_cb fw_get_memory;
static void *fw_user;
static camera_memory_t *meta, *video;
static void (*meta_release)(camera_memory_t *);
static int video_w, video_h, failures;
static unsigned frames;

/* ---- picture conversion ---- */

static void swap_vu(uint8_t *d, const uint8_t *s, int n) {
  uint32_t *dw = (uint32_t *)d;
  const uint32_t *sw = (const uint32_t *)s;
  for (n /= 4; n--;) {
    uint32_t v = *sw++;
    *dw++ = (v >> 8 & 0x00FF00FF) | (v & 0x00FF00FF) << 8;
  }
}

/* NV21 (sw x sh) -> NV12 (dw x dh), cropping the middle if the shape differs */
static void convert(uint8_t *d, int dw, int dh, const uint8_t *s, int sw, int sh) {
  const uint8_t *suv = s + sw * sh;
  uint8_t *duv = d + dw * dh;
  if (sw == dw && sh == dh) {
    memcpy(d, s, (size_t)dw * dh);
    swap_vu(duv, suv, dw * dh / 2);
    return;
  }
  static uint16_t xmap[MAX_W];
  int cw = sw, ch = sh;
  if (sw * dh > sh * dw) cw = sh * dw / dh & ~1;
  else ch = sw * dh / dw & ~1;
  int x0 = (sw - cw) / 2 & ~1, y0 = (sh - ch) / 2 & ~1;
  for (int x = 0; x < dw; x++) xmap[x] = x0 + x * cw / dw;
  for (int y = 0; y < dh; y++) {
    const uint8_t *row = s + (y0 + y * ch / dh) * sw;
    for (int x = 0; x < dw; x++) *d++ = row[xmap[x]];
  }
  for (int x = 0; x < dw / 2; x++) xmap[x] = x0 + (x * (cw / 2) / (dw / 2)) * 2;
  for (int y = 0; y < dh / 2; y++) {
    const uint8_t *row = suv + (y0 / 2 + y * (ch / 2) / (dh / 2)) * sw;
    for (int x = 0; x < dw / 2; x++) {
      *duv++ = row[xmap[x] + 1];
      *duv++ = row[xmap[x]];
    }
  }
}

/* ---- callbacks from the original HAL ---- */

static void on_meta_release(camera_memory_t *m) {
  void (*release)(camera_memory_t *) = meta_release;
  pthread_mutex_lock(&lock);
  if (m == meta) meta = NULL;
  pthread_mutex_unlock(&lock);
  m->release = release;
  release(m);
}

/* the original HAL passes no user pointer for the metadata memory */
static camera_memory_t *on_get_memory(int fd, size_t size, unsigned n, void *user) {
  camera_memory_t *m = fw_get_memory(fd, size, n, user ? user : fw_user);
  if (m && m->data && fd < 0 && size == META_SIZE && n == SLOTS) {
    pthread_mutex_lock(&lock);
    meta = m;
    meta_release = m->release;
    m->release = on_meta_release;
    pthread_mutex_unlock(&lock);
  }
  return m;
}

static void on_timestamp(int64_t ts, int32_t msg, const camera_memory_t *data,
                         unsigned index, void *user) {
  if (msg != MSG_VIDEO_FRAME || !data || data != meta) {
    fw_timestamp(ts, msg, data, index, user);
    return;
  }
  const uint32_t *r = (const uint32_t *)((const uint8_t *)data->data + index * META_SIZE);
  int w = index < SLOTS ? (int)r[3] : 0, h = index < SLOTS ? (int)r[4] : 0;
  if (!video || w < 16 || h < 16 || w > 4096 || h > 4096 || ((w | h) & 1) || !r[2]) {
    if (!failures++) LOGE("video frame %u not usable (%dx%d)", index, w, h);
    return;
  }
  int64_t t0 = 0;
  struct timespec t;
  if (frames % 100 == 0 && !clock_gettime(CLOCK_MONOTONIC, &t))
    t0 = (int64_t)t.tv_sec * 1000000 + t.tv_nsec / 1000;
  convert((uint8_t *)video->data + index * (video_w * video_h * 3 / 2), video_w,
          video_h, (const uint8_t *)(uintptr_t)r[2], w, h);
  if (frames++ % 100 == 0 && !clock_gettime(CLOCK_MONOTONIC, &t))
    LOGI("video frame %u: %dx%d -> %dx%d in %d us", frames, w, h, video_w, video_h,
         (int)((int64_t)t.tv_sec * 1000000 + t.tv_nsec / 1000 - t0));
  fw_timestamp(ts, msg, video, index, user);
}

/* ---- preview window ---- */

/* When the picture size changes at the start of a recording, the preview restarts
 * by itself and the framework then sets the same window again. The HAL answers by
 * repeating the same settings with the preview running, and Android 9 frees every
 * buffer at each of them, even if nothing changed: the HAL is left with dead
 * buffers and crashes. So drop the settings that repeat while it holds buffers. */
#define HELD 32
static preview_ops_t *win; /* the framework's window */
static void *held[HELD];
static int nheld, last_count, last_usage, last_geo[3];

static int holds_buffers(void) {
  pthread_mutex_lock(&lock);
  int n = nheld;
  pthread_mutex_unlock(&lock);
  return n;
}

static void forget_buffers(void) {
  pthread_mutex_lock(&lock);
  nheld = 0;
  pthread_mutex_unlock(&lock);
}

static int w_dequeue(preview_ops_t *w, void **buf, int *stride) {
  (void)w;
  int r = win->dequeue_buffer(win, buf, stride);
  if (r || !buf || !*buf) return r;
  pthread_mutex_lock(&lock);
  int i = 0;
  while (i < nheld && held[i] != *buf) i++;
  if (i == nheld && nheld < HELD) held[nheld++] = *buf;
  pthread_mutex_unlock(&lock);
  return r;
}

static int w_enqueue(preview_ops_t *w, void *buf) {
  (void)w;
  return win->enqueue_buffer(win, buf);
}

static int w_cancel(preview_ops_t *w, void *buf) {
  (void)w;
  pthread_mutex_lock(&lock);
  for (int i = 0; i < nheld; i++)
    if (held[i] == buf) held[i--] = held[--nheld];
  pthread_mutex_unlock(&lock);
  return win->cancel_buffer(win, buf);
}

static int w_count(preview_ops_t *w, int n) {
  (void)w;
  if (holds_buffers() && n == last_count) return 0;
  forget_buffers();
  last_count = n;
  return win->set_buffer_count(win, n);
}

static int w_geometry(preview_ops_t *w, int x, int y, int f) {
  (void)w;
  if (holds_buffers() && x == last_geo[0] && y == last_geo[1] && f == last_geo[2]) return 0;
  forget_buffers();
  last_geo[0] = x, last_geo[1] = y, last_geo[2] = f;
  return win->set_buffers_geometry(win, x, y, f);
}

static int w_usage(preview_ops_t *w, int u) {
  (void)w;
  if (holds_buffers() && u == last_usage) return 0;
  forget_buffers();
  last_usage = u;
  return win->set_usage(win, u);
}

static int w_crop(preview_ops_t *w, int l, int t, int r, int b) {
  (void)w;
  return win->set_crop(win, l, t, r, b);
}
static int w_swap(preview_ops_t *w, int i) {
  (void)w;
  return win->set_swap_interval(win, i);
}
static int w_min(const preview_ops_t *w, int *n) {
  (void)w;
  return win->get_min_undequeued_buffer_count(win, n);
}
static int w_lock(preview_ops_t *w, void *buf) {
  (void)w;
  return win->lock_buffer(win, buf);
}
static int w_time(preview_ops_t *w, int64_t t) {
  (void)w;
  return win->set_timestamp(win, t);
}

static preview_ops_t wrapped = {w_dequeue, w_enqueue, w_cancel, w_count, w_geometry, w_crop,
                                w_usage,   w_swap,    w_min,    w_lock,  w_time};

/* ---- device operations ---- */

static int set_preview_window(camera_device_t *dev, void *w) {
  if (w) win = w; /* kept when it goes away: the HAL may still give buffers back */
  return oops->set_preview_window(dev, w ? &wrapped : NULL);
}

static void set_callbacks(camera_device_t *dev, notify_cb n, data_cb d, data_ts_cb ts,
                          get_memory_cb mem, void *user) {
  fw_timestamp = ts;
  fw_get_memory = mem;
  fw_user = user;
  oops->set_callbacks(dev, n, d, ts ? on_timestamp : NULL, mem ? on_get_memory : NULL, user);
}

static int store_meta_data_in_buffers(camera_device_t *dev, int enable) {
  if (!enable) return 0;
  oops->store_meta_data_in_buffers(dev, 1); /* it needs this to record at all */
  return INVALID_OPERATION;
}

static int start_recording(camera_device_t *dev) {
  int w = 0, h = 0;
  char *params = oops->get_parameters(dev);
  if (params) {
    /* not preferred-preview-size-for-video nor video-size-values */
    const char *p = params;
    while ((p = strstr(p, "video-size="))) {
      if (p == params || p[-1] == ';') {
        w = atoi(p + 11);
        while (*p && *p != 'x' && *p != ';') p++;
        if (*p == 'x') h = atoi(p + 1);
        break;
      }
      p++;
    }
    oops->put_parameters(dev, params);
  }
  if (w < 16 || h < 16 || w > MAX_W || h > MAX_H || ((w | h) & 1)) {
    LOGE("cannot record at %dx%d", w, h);
    return INVALID_OPERATION;
  }
  if (video && (w != video_w || h != video_h)) {
    video->release(video);
    video = NULL;
  }
  if (!video) {
    video = fw_get_memory(-1, w * h * 3 / 2, SLOTS, fw_user);
    if (!video || !video->data) {
      LOGE("no memory for %dx%d video", w, h);
      if (video) video->release(video);
      video = NULL;
      return NO_MEMORY;
    }
  }
  video_w = w;
  video_h = h;
  frames = failures = 0;
  oops->store_meta_data_in_buffers(dev, 1);
  int r = oops->start_recording(dev);
  LOGI("recording %dx%d: %d", w, h, r);
  return r;
}

static void release_recording_frame(camera_device_t *dev, const void *opaque) {
  const uint8_t *p = opaque;
  if (video && p >= (uint8_t *)video->data) {
    size_t i = (p - (uint8_t *)video->data) / (video_w * video_h * 3 / 2);
    if (i < SLOTS) {
      pthread_mutex_lock(&lock);
      p = meta ? (uint8_t *)meta->data + i * META_SIZE : NULL;
      pthread_mutex_unlock(&lock);
      if (!p) return; /* the preview has already been taken down */
    }
  }
  oops->release_recording_frame(dev, p);
}

/* the memory belongs to one session: the next one cannot use it */
static void drop_video(void) {
  if (video) video->release(video);
  video = NULL;
}

static void release(camera_device_t *dev) {
  oops->release(dev);
  drop_video();
}

/* Android 9 closes the camera without calling release first. The original goes
 * first, as it stops the threads that deliver frames. */
static int close_device(camera_device_t *dev) {
  int r = oclose(dev);
  drop_video();
  forget_buffers();
  return r;
}

/* ---- module ---- */

static int load(void) {
  pthread_mutex_lock(&lock);
  if (!orig) {
    void *h = dlopen(ORIG_LIB, RTLD_NOW);
    if (h) orig = dlsym(h, "HMI");
    if (orig) orig->common.dso = h;
    else LOGE("cannot load the original camera HAL: %s", dlerror());
  }
  pthread_mutex_unlock(&lock);
  return orig ? 0 : -19;
}

static int module_open(const hw_module_t *m, const char *id, camera_device_t **dev) {
  (void)m;
  if (load()) return -19;
  int r = orig->common.methods->open(&orig->common, id, dev);
  if (r || !*dev) return r;
  if ((*dev)->ops != &ops) {
    oops = (*dev)->ops;
    ops = *oops;
    ops.set_preview_window = set_preview_window;
    ops.set_callbacks = set_callbacks;
    ops.store_meta_data_in_buffers = store_meta_data_in_buffers;
    ops.start_recording = start_recording;
    ops.release_recording_frame = release_recording_frame;
    ops.release = release;
    (*dev)->ops = &ops;
  }
  if ((*dev)->close != close_device) {
    oclose = (*dev)->close;
    (*dev)->close = close_device;
  }
  return 0;
}

static int get_number_of_cameras(void) {
  return load() ? 0 : orig->get_number_of_cameras();
}

static int get_camera_info(int id, void *info) {
  return load() ? -19 : orig->get_camera_info(id, info);
}

static const struct hw_module_methods methods = {module_open};

__attribute__((visibility("default"))) camera_module_t HMI = {
    .common = {.tag = 0x48574D54, /* 'HWMT' */
               .api_version = 1,
               .id = "camera",
               .name = "SM-T285 camera HAL (video frames for Android 9)",
               .author = "t285-lineage",
               .methods = &methods},
    .get_number_of_cameras = get_number_of_cameras,
    .get_camera_info = get_camera_info,
};
