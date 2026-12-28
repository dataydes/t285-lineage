/*
 * libbt-vendor.so shim for the Spreadtrum SC2331 "Marlin" (SM-T285).
 *
 * The Samsung/Spreadtrum library is kept, renamed to libbt-vendor-sprd.so.
 * This shim forwards every call to it and puts itself between the Bluetooth
 * HAL and the UART, because Android 9 trips over three habits of the chip:
 *
 *  1. After HCI_Reset the chip answers at once and then ignores commands for
 *     about half a second. Android 9 sends Read_Buffer_Size right away and
 *     waits for an answer that never comes. -> the answer to the reset is only
 *     handed over after RESET_QUIET_MS.
 *  2. LineageOS asks for vendor command 0xFD53 while starting and only accepts
 *     a Command Complete. The chip refuses it with a Command Status.
 *     -> that refusal is rewritten as a Command Complete with the same error.
 *  3. The chip sleeps between transfers. -> it is woken before a transfer that
 *     follows a pause, and a standard command left without an answer is sent
 *     again.
 *
 * Only opcodes are logged, never addresses or data.
 */
#define LOG_TAG "t285_bt"
#include "bionic-mini.h"

#ifndef ORIG_LIB
#define ORIG_LIB "/system/vendor/lib/libbt-vendor-sprd.so"
#endif
#ifndef BTWRITE
#define BTWRITE "/proc/bluetooth/sleep/btwrite"
#endif

#define RESET_QUIET_MS 600
#define RESEND_MS 700
#define RESEND_MAX 1
#define IDLE_WAKE_MS 100
#define IDLE_UNLOCK_MS 2000
#define WAKE_SETTLE_US 5000

#define OP_RESET 0x0C03
#define OP_LE_VENDOR_CAP 0xFD53
#define EVT_CMD_COMPLETE 0x0E
#define EVT_CMD_STATUS 0x0F

enum {
  VND_OP_USERIAL_OPEN = 3,
  VND_OP_USERIAL_CLOSE = 4,
  VND_OP_LPM_WAKE_SET_STATE = 7,
};
#define CH_MAX 4

typedef struct {
  size_t size;
  int (*init)(const void *cb, unsigned char *bdaddr);
  int (*op)(int opcode, void *param);
  void (*cleanup)(void);
} bt_vendor_interface_t;

typedef struct {
  uint8_t d[16384];
  size_t n;
} buf_t;

static const bt_vendor_interface_t *orig;
static int uart = -1, hal_side = -1, my_side = -1, wake_fd = -1;
static int stop_pipe[2] = {-1, -1};
static pthread_t thread;
static int running;

/* proxy state, only touched by the proxy thread */
static buf_t from_hal, to_uart, from_uart, to_hal;
static int64_t quiet_until, last_io, cmd_sent;
static int wake_held, cmd_tries, cmd_len;
static uint16_t cmd_op;
static uint8_t cmd_copy[260];

static int64_t now_ms(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

static void drop(buf_t *b, size_t n) {
  b->n -= n;
  memmove(b->d, b->d + n, b->n);
}

static void put(buf_t *b, const uint8_t *p, size_t n) {
  memcpy(b->d + b->n, p, n);
  b->n += n;
}

static size_t room(const buf_t *b) { return sizeof(b->d) - b->n; }

/* Size of the H4 packet at the start of b: 0 = incomplete, -1 = not a packet */
static int h4_size(const buf_t *b) {
  size_t need;
  if (!b->n) return 0;
  switch (b->d[0]) {
    case 1: /* command */
      if (b->n < 4) return 0;
      need = 4 + b->d[3];
      break;
    case 2: /* ACL */
      if (b->n < 5) return 0;
      need = 5 + (b->d[3] | b->d[4] << 8);
      if (need > sizeof(b->d) / 2) return -1;
      break;
    case 3: /* SCO */
      if (b->n < 4) return 0;
      need = 4 + b->d[3];
      break;
    case 4: /* event */
      if (b->n < 3) return 0;
      need = 3 + b->d[2];
      break;
    default:
      return -1;
  }
  return b->n >= need ? (int)need : 0;
}

static void btwrite(char c) {
  if (wake_fd >= 0 && write(wake_fd, &c, 1) != 1)
    LOGW("btwrite %c: error %d", c, errno);
}

static void wake_chip(void) {
  btwrite('1');
  wake_held = 1;
  usleep(WAKE_SETTLE_US);
}

/* HAL -> chip: move one whole packet at a time */
static void handle_tx(int64_t now) {
  int n;
  while (now >= quiet_until && (n = h4_size(&from_hal)) != 0) {
    if (n < 0) {
      LOGE("HAL sent an unknown packet type %02x", from_hal.d[0]);
      drop(&from_hal, 1);
      continue;
    }
    if (room(&to_uart) < (size_t)n) return;
    if (now - last_io >= IDLE_WAKE_MS) wake_chip();
    last_io = now;
    if (from_hal.d[0] == 1) {
      cmd_op = from_hal.d[1] | from_hal.d[2] << 8;
      cmd_len = n;
      cmd_tries = 0;
      cmd_sent = now;
      memcpy(cmd_copy, from_hal.d, n);
      LOGI("command %04x", cmd_op);
    }
    put(&to_uart, from_hal.d, n);
    drop(&from_hal, n);
  }
}

/* chip -> HAL */
static void handle_rx(int64_t now) {
  int n;
  while (now >= quiet_until && (n = h4_size(&from_uart)) != 0) {
    uint8_t *p = from_uart.d;
    if (n < 0) { /* the HAL would abort on this byte */
      LOGW("dropped stray byte %02x", p[0]);
      drop(&from_uart, 1);
      continue;
    }
    if (room(&to_hal) < (size_t)n + 1) return;
    if (p[0] == 4 && (p[1] == EVT_CMD_COMPLETE || p[1] == EVT_CMD_STATUS)) {
      int is_status = p[1] == EVT_CMD_STATUS;
      if (n >= (is_status ? 7 : 6)) {
        uint16_t op = is_status ? p[5] | p[6] << 8 : p[4] | p[5] << 8;
        int status = is_status ? p[3] : n > 6 ? p[6] : -1;
        if (op) LOGI("answer %04x status %d", op, status);
        if (cmd_len && op == cmd_op) cmd_len = 0;
        if (op == OP_RESET && !is_status) {
          /* hold this answer, and everything else, until the chip listens */
          static int64_t held;
          if (now - held > 2 * RESET_QUIET_MS) {
            held = now;
            quiet_until = now + RESET_QUIET_MS;
            return;
          }
          held = 0;
        }
        if (op == OP_LE_VENDOR_CAP && is_status && status) {
          uint8_t done[7] = {4, EVT_CMD_COMPLETE, 4, p[4], p[5], p[6], p[3]};
          put(&to_hal, done, sizeof(done));
          drop(&from_uart, n);
          continue;
        }
      }
    }
    put(&to_hal, p, n);
    drop(&from_uart, n);
  }
}

static void handle_resend(int64_t now) {
  if (!cmd_len || now - cmd_sent < RESEND_MS) return;
  /* never repeat a reset or a vendor command */
  if (cmd_op == OP_RESET || (cmd_op >> 10) == 0x3F || cmd_tries >= RESEND_MAX ||
      room(&to_uart) < (size_t)cmd_len) {
    LOGW("no answer to %04x", cmd_op);
    cmd_len = 0;
    return;
  }
  LOGW("no answer to %04x, sending it again", cmd_op);
  wake_chip();
  put(&to_uart, cmd_copy, cmd_len);
  cmd_tries++;
  cmd_sent = last_io = now;
}

/* 0 = fine (also when nothing could be done now), -1 = the other end is gone */
static int fill(int fd, buf_t *b) {
  ssize_t r = read(fd, b->d + b->n, room(b));
  if (r > 0) b->n += r;
  if (r == 0) return -1;
  return r < 0 && errno != EAGAIN && errno != EINTR ? -1 : 0;
}

static int flush(int fd, buf_t *b) {
  ssize_t r = write(fd, b->d, b->n);
  if (r > 0) drop(b, r);
  return r < 0 && errno != EAGAIN && errno != EINTR ? -1 : 0;
}

static void *proxy(void *unused) {
  (void)unused;
  for (;;) {
    int64_t now = now_ms();
    handle_rx(now);
    handle_tx(now);
    handle_resend(now);
    if (wake_held && now - last_io >= IDLE_UNLOCK_MS && !to_uart.n) {
      btwrite('2');
      wake_held = 0;
    }

    int timeout = -1;
    if (now < quiet_until) timeout = (int)(quiet_until - now);
    else if (cmd_len) timeout = 50;
    else if (wake_held) timeout = 500;

    struct pollfd p[3] = {
        {uart, (room(&from_uart) ? POLLIN : 0) | (to_uart.n ? POLLOUT : 0), 0},
        {my_side, (room(&from_hal) ? POLLIN : 0) | (to_hal.n ? POLLOUT : 0), 0},
        {stop_pipe[0], POLLIN, 0}};
    if (poll(p, 3, timeout) < 0) {
      if (errno == EINTR) continue;
      LOGE("poll: error %d", errno);
      break;
    }
    if (p[2].revents) break;
    if (p[0].revents & POLLIN) {
      last_io = now_ms();
      if (fill(uart, &from_uart)) { LOGE("UART read: error %d", errno); break; }
    } else if (p[0].revents & (POLLERR | POLLHUP)) {
      LOGE("UART closed");
      break;
    }
    if ((p[0].revents & POLLOUT) && flush(uart, &to_uart)) {
      LOGE("UART write: error %d", errno);
      break;
    }
    if (p[1].revents & POLLIN) {
      if (fill(my_side, &from_hal)) break;
    } else if (p[1].revents & (POLLERR | POLLHUP)) {
      break;
    }
    if ((p[1].revents & POLLOUT) && flush(my_side, &to_hal)) break;
  }
  if (wake_held) btwrite('2');
  wake_held = 0;
  return NULL;
}

static void nonblock(int fd) {
  fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
}

static void close_fd(int *fd) {
  if (*fd >= 0) close(*fd);
  *fd = -1;
}

static void stop_proxy(void) {
  if (running) {
    char c = 0;
    if (write(stop_pipe[1], &c, 1) != 1) LOGE("stop: error %d", errno);
    pthread_join(thread, NULL);
    running = 0;
  }
  close_fd(&hal_side);
  close_fd(&my_side);
  close_fd(&stop_pipe[0]);
  close_fd(&stop_pipe[1]);
  close_fd(&wake_fd);
  uart = -1; /* closed by the original library */
}

static int open_uart(int *fds) {
  int n = orig->op(VND_OP_USERIAL_OPEN, fds);
  if (n != 1 || fds[0] < 0) {
    LOGE("the original library returned %d channels", n);
    return n;
  }
  int sv[2];
  stop_proxy();
  if (pipe(stop_pipe) || socketpair(AF_UNIX, SOCK_STREAM, 0, sv)) {
    LOGE("no proxy (error %d), using the UART directly", errno);
    return n;
  }
  uart = fds[0];
  hal_side = sv[0];
  my_side = sv[1];
  nonblock(uart);
  nonblock(my_side);
  wake_fd = open(BTWRITE, O_WRONLY | O_CLOEXEC);
  if (wake_fd < 0) LOGW("%s: error %d", BTWRITE, errno);
  from_hal.n = to_uart.n = from_uart.n = to_hal.n = 0;
  quiet_until = last_io = 0;
  cmd_len = wake_held = 0;
  if (pthread_create(&thread, NULL, proxy, NULL)) {
    LOGE("no proxy thread, using the UART directly");
    fcntl(uart, F_SETFL, fcntl(uart, F_GETFL) & ~O_NONBLOCK);
    stop_proxy();
    return n;
  }
  running = 1;
  for (int i = 0; i < CH_MAX; i++) fds[i] = hal_side;
  LOGI("proxy running");
  return n;
}

static int shim_init(const void *cb, unsigned char *bdaddr) {
  if (!orig) {
    void *h = dlopen(ORIG_LIB, RTLD_NOW);
    if (h) orig = dlsym(h, "BLUETOOTH_VENDOR_LIB_INTERFACE");
    if (!orig) {
      LOGE("cannot load the original library: %s", dlerror());
      return -1;
    }
  }
  return orig->init(cb, bdaddr);
}

static int shim_op(int opcode, void *param) {
  if (!orig) return -1;
  switch (opcode) {
    case VND_OP_USERIAL_OPEN:
      return open_uart(param);
    case VND_OP_USERIAL_CLOSE:
      stop_proxy();
      break;
    case VND_OP_LPM_WAKE_SET_STATE:
      return 0; /* the proxy looks after the wake line */
  }
  return orig->op(opcode, param);
}

static void shim_cleanup(void) {
  stop_proxy();
  if (orig) orig->cleanup();
}

__attribute__((visibility("default")))
const bt_vendor_interface_t BLUETOOTH_VENDOR_LIB_INTERFACE = {
    sizeof(bt_vendor_interface_t), shim_init, shim_op, shim_cleanup};
