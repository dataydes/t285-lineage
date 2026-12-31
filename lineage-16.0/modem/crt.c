// Start and end of a shared library, as bionic's crtbegin_so does.
__attribute__((visibility("hidden"))) void *__dso_handle = &__dso_handle;
extern void __cxa_finalize(void *);
__attribute__((destructor, visibility("hidden"))) static void done(void) { __cxa_finalize(&__dso_handle); }
