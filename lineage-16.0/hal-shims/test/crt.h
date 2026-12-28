/* Start-up code so the tests run under the ROM's own linker and libc. */
#include "../bionic-mini.h"
int main(int, char **);
void exit(int) __attribute__((noreturn));
int printf(const char *, ...) __attribute__((format(printf, 1, 2)));
typedef void (*fn_t)(void);
static fn_t none[] = {(fn_t)-1, 0};
struct structors { fn_t *a, *b, *c; };
void __libc_init(void *, void (*)(void), int (*)(int, char **), const struct structors *);
__attribute__((used)) static void start_c(void *sp) {
  static const struct structors s = {none, none, none};
  __libc_init(sp, 0, main, &s);
}
__attribute__((naked, visibility("default"))) void _start(void) {
  __asm__("mov r0, sp\n bl start_c\n");
}
static int failures;
#define CHECK(c, ...) do { int ok_ = !!(c); failures += !ok_; \
  printf("%s ", ok_ ? "ok  " : "FAIL"); printf(__VA_ARGS__); printf("\n"); } while (0)
static inline int64_t ms(void) {
  struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
  return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}
