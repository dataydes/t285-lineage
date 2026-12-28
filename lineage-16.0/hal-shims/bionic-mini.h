/* Minimal declarations for the 32-bit ARM bionic libc of Android 9.
 * Lets the shims build with a plain clang + lld, without the NDK. */
#pragma once
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

typedef long ssize_t;
typedef long time_t;
typedef long pthread_t;
struct timespec { time_t tv_sec; long tv_nsec; };
struct pollfd { int fd; short events; short revents; };
#define POLLIN 1
#define POLLOUT 4
#define POLLERR 8
#define POLLHUP 16
#define O_WRONLY 1
#define O_NONBLOCK 04000
#define O_CLOEXEC 02000000
#define F_GETFL 3
#define F_SETFL 4
#define AF_UNIX 1
#define SOCK_STREAM 1
#define CLOCK_MONOTONIC 1
#define RTLD_NOW 2
#define EINTR 4
#define EAGAIN 11
/* bionic, 32 bit: a mutex is 4 bytes and zero is a valid initial value */
typedef struct { int32_t priv[1]; } pthread_mutex_t;

int open(const char *, int, ...);
int close(int);
ssize_t read(int, void *, size_t);
ssize_t write(int, const void *, size_t);
int fcntl(int, int, ...);
int poll(struct pollfd *, unsigned, int);
int pipe(int[2]);
int socketpair(int, int, int, int[2]);
int usleep(unsigned);
int clock_gettime(int, struct timespec *);
int *__errno(void);
#define errno (*__errno())
void *malloc(size_t);
void *calloc(size_t, size_t);
void free(void *);
void *memcpy(void *, const void *, size_t);
void *memmove(void *, const void *, size_t);
void *memset(void *, int, size_t);
char *strstr(const char *, const char *);
int atoi(const char *);
int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
int pthread_join(pthread_t, void **);
int pthread_mutex_lock(pthread_mutex_t *);
int pthread_mutex_unlock(pthread_mutex_t *);
void *dlopen(const char *, int);
void *dlsym(void *, const char *);
const char *dlerror(void);
int __android_log_print(int, const char *, const char *, ...)
    __attribute__((format(printf, 3, 4)));
#define LOGI(...) __android_log_print(4, LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(5, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(6, LOG_TAG, __VA_ARGS__)
