/*
 * libsec-ril.so (Android 5.1) calls pthread_mutexattr_settype() on a
 * pthread_mutexattr_t it never initialised.  Lollipop only looked at the type,
 * so the stack garbage was harmless.  Android 9 keeps the other bits and
 * reads bit 4 as "process shared" and bit 5 as "priority inherit"; with both
 * set pthread_mutex_init() returns EINVAL, which the driver ignores, and the
 * mutex is left as a NORMAL one.  The driver's List class locks it twice from
 * the same thread, so the main event loop hangs forever in SecRil::Init().
 *
 * This definition drops the garbage.  The library is linked with -z global
 * (DF_1_GLOBAL) so that it is found before the one in libc, which comes first
 * in the DT_NEEDED list of libsec-ril.so.  It only affects the rild process,
 * where nothing calls setpshared()/setprotocol() before settype().
 */
#include <errno.h>
#include <pthread.h>

extern "C" __attribute__((visibility("default")))
int pthread_mutexattr_settype(pthread_mutexattr_t* attr, int type) {
    if (type < PTHREAD_MUTEX_NORMAL || type > PTHREAD_MUTEX_ERRORCHECK) return EINVAL;
    *attr = type;
    return 0;
}
