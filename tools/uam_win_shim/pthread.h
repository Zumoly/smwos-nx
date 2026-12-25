/* smwos-nx: build-only shim so app/thirdparty/uam compiles with LLVM clang (MSVC target) on a PC without MinGW.
   uam compiles on one thread per process (its own note), so these mutexes are no-ops, as upstream uam's stub was. */
#pragma once
typedef struct { int unused; } pthread_mutex_t;
typedef struct { int type; } pthread_mutexattr_t;
#define PTHREAD_MUTEX_NORMAL 0
#define PTHREAD_MUTEX_RECURSIVE 1
#define PTHREAD_MUTEX_INITIALIZER {0}
static inline int pthread_mutexattr_init(pthread_mutexattr_t *a) { a->type = 0; return 0; }
static inline int pthread_mutexattr_settype(pthread_mutexattr_t *a, int t) { a->type = t; return 0; }
static inline int pthread_mutexattr_destroy(pthread_mutexattr_t *a) { (void)a; return 0; }
static inline int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *a) { (void)m; (void)a; return 0; }
static inline int pthread_mutex_destroy(pthread_mutex_t *m) { (void)m; return 0; }
static inline int pthread_mutex_lock(pthread_mutex_t *m) { (void)m; return 0; }
static inline int pthread_mutex_unlock(pthread_mutex_t *m) { (void)m; return 0; }
