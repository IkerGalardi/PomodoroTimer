#ifndef CORE_SPSC_QUEUE_H
#define CORE_SPSC_QUEUE_H

#include <stddef.h>
#include <stdbool.h>

#define core_spscqueue(T) struct { \
    T *elements;                  \
    size_t head;                  \
    size_t tail;                  \
    size_t count;                 \
}

#define core_spscqueue_full(queue) \
    ({ \
        __typeof__(queue) q = queue; \
        q->head - q->tail == q->count; \
    })

#define core_spscqueue_empty(queue) \
    ({ \
        __typeof__(queue) q = queue; \
        q->tail - q->head == 0; \
    })

void __core_spscqueue_from_buffer(void *queue, void *buffer, size_t size, size_t elem_size);
#define core_spscqueue_from_buffer(q, buffer, size) \
    __core_spscqueue_from_buffer((q), buffer, size, sizeof(*((q)->elements)))

void *__core_spscqueue_in_buffer(void *buffer, size_t size, size_t elem_size);
#define core_spscqueue_in_buffer(T, buffer, size) \
    __core_spscqueue_in_buffer(buffer, size, sizeof(T))

bool __core_spscqueue_push(void *queue, void *elem, size_t elem_size);
#define core_spscqueue_push(queue, ...) \
    ({ \
        __typeof__(*(queue)->elements) __el = __VA_ARGS__; \
        __core_spscqueue_push(queue, &__el, sizeof(__el)); \
    })

bool __core_spscqueue_pop(void *queue, void *elem, size_t elem_size);
#define core_spscqueue_pop(queue, element) \
    __core_spscqueue_pop(queue, element, sizeof(*((queue)->elements)))

#endif // CORE_SPSC_QUEUE_H
