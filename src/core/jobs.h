#pragma once
#include <stdint.h>
typedef void (*JobFn)(uint32_t begin, uint32_t end, void *ctx);

int jobs_init(uint32_t worker_count);   // 0 = single-threaded
void jobs_shutdown(void);
void parallel_for(uint32_t count, uint32_t chunk, JobFn fn, void *ctx);

int hardwar_thread_count();