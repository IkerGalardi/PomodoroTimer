#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

#include "spscqueue.h"

#define EVENT_TYPE_ENTER    0
#define EVENT_TYPE_EXIT     1
#define EVENT_TYPE_INSTANT  2

typedef struct
{
    void *fn;
    uint64_t cycle;
    uint8_t event_type;
} event;

__attribute__((no_instrument_function))
static inline uint64_t read_cntvct(void) {
    uint64_t val;
    __asm__ __volatile__("isb\n\tmrs %0, cntvct_el0" : "=r"(val));
    return val;
}

__attribute__((no_instrument_function))
static inline uint64_t read_cntfrq(void) {
    uint64_t freq;
    __asm__ __volatile__("mrs %0, cntfrq_el0" : "=r"(freq));
    return freq;
}

core_spscqueue(event) event_queue;

void __attribute__((no_instrument_function))
profiler_add_instant()
{
    event evt = {
        .fn = 0,
        .cycle = read_cntvct(),
        .event_type = EVENT_TYPE_ENTER
    };
    core_spscqueue_push(&event_queue, evt);
}


__attribute__((constructor,no_instrument_function))
void init_queue()
{
    const int buffer_size = 1024*1024 * 16;
    void *buffer = malloc(buffer_size);

    core_spscqueue_from_buffer(&event_queue, buffer, buffer_size);
}

__attribute__((destructor,no_instrument_function))
void out_queue()
{
    FILE *profile = fopen("out.prof", "ax");
    assert(profile != NULL);
    uint64_t freq = read_cntfrq();
    fwrite(&freq, sizeof(uint64_t), 1, profile);
    fwrite(event_queue.elements, sizeof(event), event_queue.head, profile);
    fflush(profile);
    fclose(profile);
}

__attribute__((no_instrument_function))
void __cyg_profile_func_enter(void *this_fn, void *call_site)
{
    event evt = {
        .fn = this_fn,
        .cycle = read_cntvct(),
        .event_type = EVENT_TYPE_ENTER
    };
    core_spscqueue_push(&event_queue, evt);
}

__attribute__((no_instrument_function))
void __cyg_profile_func_exit(void *this_fn, void *call_site)
{
    event evt = {
        .fn = this_fn,
        .cycle = read_cntvct(),
        .event_type = EVENT_TYPE_EXIT
    };
    core_spscqueue_push(&event_queue, evt);
}
