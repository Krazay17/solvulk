#include "jobs.h"
#include <stdatomic.h>
#include <stdbool.h>

/* ---------- platform shim (the ONLY platform-specific part) ---------- */
#if defined(ENGINE_NO_THREADS)
  #define HAS_THREADS 0
#elif defined(_WIN32)
  #define HAS_THREADS 1
  #include <windows.h>
  typedef HANDLE           Thread;
  typedef SRWLOCK          Mutex;
  typedef CONDITION_VARIABLE Cond;
  typedef DWORD (WINAPI *ThreadFn)(void *);
typedef struct { void (*f)(void *); void *a; } ThreadStart;

static DWORD WINAPI thread_tramp(LPVOID p) {
    ThreadStart s = *(ThreadStart *)p;   // copy out, then free
    HeapFree(GetProcessHeap(), 0, p);
    s.f(s.a);
    return 0;
}

static bool thread_start(Thread *t, void (*f)(void *), void *a) {
    ThreadStart *s = HeapAlloc(GetProcessHeap(), 0, sizeof *s);
    if (!s) return false;
    s->f = f; s->a = a;
    *t = CreateThread(NULL, 0, thread_tramp, s, 0, NULL);
    if (!*t) { HeapFree(GetProcessHeap(), 0, s); return false; }
    return true;
}
  static void thread_join(Thread t)   { WaitForSingleObject(t, INFINITE); CloseHandle(t); }
  static void mutex_init(Mutex *m)    { InitializeSRWLock(m); }
  static void mutex_lock(Mutex *m)    { AcquireSRWLockExclusive(m); }
  static void mutex_unlock(Mutex *m)  { ReleaseSRWLockExclusive(m); }
  static void cond_init(Cond *c)      { InitializeConditionVariable(c); }
  static void cond_wait(Cond *c, Mutex *m) { SleepConditionVariableSRW(c, m, INFINITE, 0); }
  static void cond_broadcast(Cond *c) { WakeAllConditionVariable(c); }
  static void cpu_pause(void)         { YieldProcessor(); }
  int hardwar_thread_count() {SYSTEM_INFO sysinfo; GetSystemInfo(&sysinfo); return sysinfo.dwNumberOfProcessors;}
#else  /* Emscripten (-pthread), Linux, macOS */
  #define HAS_THREADS 1
  #include <pthread.h>
  typedef pthread_t       Thread;
  typedef pthread_mutex_t Mutex;
  typedef pthread_cond_t  Cond;
  typedef struct { void (*f)(void *); void *a; } Tramp;
  static void *tramp(void *p) { Tramp t = *(Tramp *)p; free(p); t.f(t.a); return NULL; }
  #include <stdlib.h>
  static bool thread_start(Thread *t, void (*f)(void *), void *a) {
      Tramp *w = malloc(sizeof *w); w->f = f; w->a = a;
      return pthread_create(t, NULL, tramp, w) == 0;
  }
  static void thread_join(Thread t)   { pthread_join(t, NULL); }
  static void mutex_init(Mutex *m)    { pthread_mutex_init(m, NULL); }
  static void mutex_lock(Mutex *m)    { pthread_mutex_lock(m); }
  static void mutex_unlock(Mutex *m)  { pthread_mutex_unlock(m); }
  static void cond_init(Cond *c)      { pthread_cond_init(c, NULL); }
  static void cond_wait(Cond *c, Mutex *m) { pthread_cond_wait(c, m); }
  static void cond_broadcast(Cond *c) { pthread_cond_broadcast(c); }
  static void cpu_pause(void)         { sched_yield(); }
  #include <sched.h>
#endif

/* ---------- job system (platform independent) ---------- */
#define MAX_WORKERS 32

static struct {
#if HAS_THREADS
    Thread threads[MAX_WORKERS];
    Mutex  mtx;
    Cond   wake;
#endif
    uint32_t n_workers;
    bool     quit;
    uint32_t generation;          // guarded by mtx
    JobFn    fn;  void *ctx;
    uint32_t count, chunk;
    
    atomic_uint next;             // next index to claim
    atomic_uint remaining;        // items not yet finished
    atomic_uint inflight;         // workers currently inside a job
} P;

static void run_chunks(void) {
    for (;;) {
        uint32_t b = atomic_fetch_add(&P.next, P.chunk);
        if (b >= P.count) return;
        uint32_t e = b + P.chunk < P.count ? b + P.chunk : P.count;
        P.fn(b, e, P.ctx);
        atomic_fetch_sub(&P.remaining, e - b);
    }
}

#if HAS_THREADS
static void worker(void *unused) {
    (void)unused;
    uint32_t seen = 0;
    for (;;) {
        mutex_lock(&P.mtx);
        while (!P.quit && P.generation == seen) cond_wait(&P.wake, &P.mtx);
        if (P.quit) { mutex_unlock(&P.mtx); return; }
        seen = P.generation;
        atomic_fetch_add(&P.inflight, 1);   // entered under lock
        mutex_unlock(&P.mtx);
        run_chunks();
        atomic_fetch_sub(&P.inflight, 1);
    }
}
#endif

int jobs_init(uint32_t n) {
#if HAS_THREADS
    if (n > MAX_WORKERS) n = MAX_WORKERS;
    mutex_init(&P.mtx); cond_init(&P.wake);
    for (uint32_t i = 0; i < n; i++)
        if (!thread_start(&P.threads[P.n_workers], worker, NULL)) break;
        else P.n_workers++;
#else
    (void)n;
#endif
    return 0;
}

void jobs_shutdown(void) {
#if HAS_THREADS
    mutex_lock(&P.mtx); P.quit = true; cond_broadcast(&P.wake); mutex_unlock(&P.mtx);
    for (uint32_t i = 0; i < P.n_workers; i++) thread_join(P.threads[i]);
    P.n_workers = 0;
#endif
}

void parallel_for(uint32_t count, uint32_t chunk, JobFn fn, void *ctx) {
    if (!count) return;
    if (!chunk) chunk = 1;
    if (P.n_workers == 0 || count <= chunk) { fn(0, count, ctx); return; }  // inline fallback

#if HAS_THREADS
    mutex_lock(&P.mtx);
    P.fn = fn; P.ctx = ctx; P.count = count; P.chunk = chunk;
    atomic_store(&P.next, 0);
    atomic_store(&P.remaining, count);
    P.generation++;
    cond_broadcast(&P.wake);
    mutex_unlock(&P.mtx);

    run_chunks();                                   // caller helps
    while (atomic_load(&P.remaining) != 0 ||        // spin, never block the browser main thread
           atomic_load(&P.inflight)  != 0) cpu_pause();
#endif
}