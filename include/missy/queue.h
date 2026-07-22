#pragma once

#include "macro_utils.h"
#include "types.h"
#include "iterator.h"
#include "memory.h"

typedef struct Queue {
    Allocator *alloc;
    ubyte *data;
    usize len, capacity, head, tail;
    const usize item_size, item_align, stride;
} Queue;

#define SmartQueue Queue destructor(queue_destroy)

Queue _queue_new(usize capacity, const usize item_size, const usize item_align);
#define queue_new(Cap, Type) _queue_new((Cap), sizeof(Type), alignof(Type))

Queue _queue_new_ex(Allocator *alloc, usize capacity, const usize item_size, const usize item_align);
#define queue_new_ex(Alloc, Cap, Type) _queue_new((Alloc), (Cap), sizeof(Type), alignof(Type))

void queue_destroy(Queue *queue);

Queue queue_clone(Queue *queue);
Queue queue_clone_ex(Allocator *alloc, Queue *queue);

void queue_enqueue(Queue *queue, const void *item);
void *queue_dequeue(Queue *queue);
void *queue_peek(Queue *queue);
void queue_clear(Queue *queue);

void queue_forEach(Queue *queue, MISSY_CLOSURE(void, fn, void *));
void queue_forEachDequeue(Queue *queue, MISSY_CLOSURE(void, fn, void *));

Iterator queue_iterator(Queue *queue);