#include "spscqueue.h"

#include <string.h>
#include <assert.h>

__attribute__((no_instrument_function))
void __core_spscqueue_from_buffer(void *queue, void *buffer, size_t size, size_t elem_size)
{
    core_spscqueue(void) *result = queue;
    result->elements = buffer;
    result->head = 0;
    result->tail = 0;
    result->count = size / elem_size;
}

void *__core_spscqueue_in_buffer(void *buffer, size_t size, size_t elem_size) {
    // The buffer needs to hold at least the queue metadata and one element.
    if (size < sizeof(core_spscqueue(void *)) + elem_size) {
        return NULL;
    }

    core_spscqueue(void) *queue = buffer;
    queue->elements = (void *)(queue+1);
    queue->head = 0;
    queue->tail = 0;
    queue->count = (size - sizeof(core_spscqueue(void *))) / elem_size;

    return buffer;
}

__attribute__((no_instrument_function))
bool __core_spscqueue_push(void *queue, void *elem, size_t elem_size)
{
    core_spscqueue(char) *cqueue = queue;
    assert(cqueue->elements != NULL);
    assert(cqueue->count != 0);

    if (core_spscqueue_full(cqueue) == true) {
        return false;
    }

    size_t index = cqueue->head % cqueue->count;
    memcpy(&cqueue->elements[index * elem_size], elem, elem_size);
    cqueue->head++;

    return true;
}

bool __core_spscqueue_pop(void *queue, void *elem, size_t elem_size)
{
    core_spscqueue(char) *cqueue = queue;
    assert(cqueue->elements != NULL);
    assert(cqueue->count != 0);

    if (core_spscqueue_empty(cqueue)) {
        return false;
    }

    size_t index = cqueue->tail % cqueue->count;
    memcpy(elem, &cqueue->elements[index * elem_size], elem_size);
    cqueue->tail++;

    return true;
}
