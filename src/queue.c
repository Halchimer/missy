#include <missy/queue.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Queue _queue_new(usize capacity, const usize item_size,const usize item_align) {
    return _queue_new_ex(&GlobalMallocAllocator, capacity, item_size, item_align);
}

Queue _queue_new_ex(Allocator *alloc, usize capacity, const usize item_size, const usize item_align) {
    const usize stride = (item_size + item_align - 1) & ~(item_align - 1);
    return (Queue) {
        alloc,
        allocator_alignedAlloc(alloc, capacity * stride, item_align),
        0,
        capacity,
        0,
        0,
        item_size, item_align, stride
    };
}

void queue_destroy(Queue *queue) {
    if (!queue) return;
    if (!queue->data || !queue->alloc) return;
    if (!allocator_hasFree(queue->alloc)) return;

    allocator_alignedFree(queue->alloc, queue->data);
}

Queue queue_clone(Queue *queue) {
    queue_clone_ex(queue->alloc, queue);
}

Queue queue_clone_ex(Allocator *alloc, Queue *queue) {
    Queue out = _queue_new_ex(alloc, queue->capacity, queue->item_size, queue->item_align);
    memcpy(out.data, queue->data, queue->capacity * queue->stride);
    return out;
}

void queue_enqueue(Queue *queue, const void *item) {
    if (queue->len == queue->capacity) {
        usize newcap = queue->capacity * 2;

        if (! allocator_hasRealloc(queue->alloc)) {
            fprintf(stderr, "Queue allocator can't reallocate.");
            return;
        }
        queue->data = allocator_alignedRealloc(queue->alloc, queue->data, queue->capacity * queue->stride ,newcap * queue->stride, queue->item_align);
        queue->capacity = newcap;
    }

    queue->tail = (queue->len++)%queue->capacity;
    memcpy(
        MISSY_GET_PTR_IDX(queue->data, queue->tail, queue->stride),
        item,
        queue->item_size
        );
}

void * queue_dequeue(Queue *queue) {
    if (queue->len == 0) return nullptr;
    queue->head = (queue->head + 1)%queue->capacity;
    queue->len--;
    return MISSY_GET_PTR_IDX(queue->data, queue->head - 1, queue->stride);
}

void * queue_peek(Queue *queue) {
    if (queue->len == 0) return nullptr;
    return MISSY_GET_PTR_IDX(queue->data, queue->head, queue->stride);
}

void queue_clear(Queue *queue) {
    queue->len = 0;
    queue->head = 0;
    queue->tail = 0;
}

void queue_forEach(Queue *queue, MISSY_CLOSURE(void, fn, void *)) {
    for (usize i = 0; i < queue->len; ++i)
        fn(MISSY_GET_PTR_IDX(queue->data, (queue->head + i)%queue->capacity, queue->stride));
}
void queue_forEachDequeue(Queue *queue, MISSY_CLOSURE(void, fn, void *)) {
    while (queue->len > 0)
        fn(queue_dequeue(queue));
}

void *IteratorQueue_next(Iterator *iterator) {
    Queue *queue = (Queue*)iterator->obj;
    void *out = iterator->state;
    iterator->state = (byte*)iterator->state + queue->stride;
    return out;

}

bool IteratorQueue_hasNext(Iterator *iterator) {
    Queue *queue = (Queue*)iterator->obj;
    return (byte*)iterator->state < MISSY_GET_PTR_IDX(queue->data, queue->tail + 1, queue->stride);
}

Iterator queue_iterator(Queue *queue) {
    return (Iterator){
        .obj = queue,
        .state = MISSY_GET_PTR_IDX(queue->data, queue->head, queue->stride),
        .interface = (IteratorInterface) {
            .next = &IteratorQueue_next,
            .has_next = &IteratorQueue_hasNext,
        }
    };
}
