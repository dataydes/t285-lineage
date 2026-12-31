// The two functions of libhardware_legacy that libril uses.
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { PARTIAL_WAKE_LOCK = 1, FULL_WAKE_LOCK = 2 };
int acquire_wake_lock(int lock, const char* id);
int release_wake_lock(const char* id);
#ifdef __cplusplus
}
#endif
