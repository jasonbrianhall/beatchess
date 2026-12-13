/*
 * pthread.h for the MS-DOS build of BeatChess.
 *
 * DJGPP has no pthreads. SDL3's DOS port has threads, but they are
 * cooperative: a thread runs until it yields (SDL_Delay, a contended mutex,
 * ...). This maps the few pthread calls BeatChess makes onto SDL3 threads:
 *
 *   - usleep() becomes a yielding SDL_Delay and a cancellation point;
 *   - the AI search yields by itself every few milliseconds
 *     (BEATCHESS_YIELD_POINT in beatchess.cpp, dos_coop_yield here);
 *   - pthread_cancel is deferred: the thread leaves at its next usleep or
 *     yield point, which is all chess_cleanup_thinking_state needs.
 *
 * Implemented in dos_compat.c.
 */
#ifndef BEATCHESS_DOS_PTHREAD_H
#define BEATCHESS_DOS_PTHREAD_H

#include <unistd.h>   /* declare usleep before it becomes a macro */
#include <SDL3/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct dos_pthread* pthread_t;
typedef SDL_Mutex*     pthread_mutex_t;
typedef SDL_Condition* pthread_cond_t;
typedef int pthread_attr_t;
typedef int pthread_mutexattr_t;
typedef int pthread_condattr_t;

#define PTHREAD_CANCELED ((void*)-1)

int  pthread_create(pthread_t* t, const pthread_attr_t* attr, void* (*fn)(void*), void* arg);
int  pthread_join(pthread_t t, void** ret);
int  pthread_detach(pthread_t t);
int  pthread_cancel(pthread_t t);
void pthread_testcancel(void);

int  pthread_mutex_init(pthread_mutex_t* m, const pthread_mutexattr_t* attr);
int  pthread_mutex_destroy(pthread_mutex_t* m);
int  pthread_mutex_lock(pthread_mutex_t* m);
int  pthread_mutex_unlock(pthread_mutex_t* m);

int  pthread_cond_init(pthread_cond_t* c, const pthread_condattr_t* attr);
int  pthread_cond_destroy(pthread_cond_t* c);
int  pthread_cond_wait(pthread_cond_t* c, pthread_mutex_t* m);
int  pthread_cond_signal(pthread_cond_t* c);
int  pthread_cond_broadcast(pthread_cond_t* c);

/* A yielding sleep that is also a cancellation point. */
int  dos_usleep(unsigned int usec);
#define usleep(us) dos_usleep(us)

/* Called from the hot loop of the AI search: yields to the other threads
 * when this one has had its slice. */
void dos_coop_yield(void);

#ifdef __cplusplus
}
#endif

#endif /* BEATCHESS_DOS_PTHREAD_H */
