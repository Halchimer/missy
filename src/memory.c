#include <missy/memory.h>

#include <stdio.h>
#include <mem.h>

void * smart_move(void **ptr) {
    void *out = *ptr;
    *ptr = nullptr;
    return out;
}

void ref_free(struct Ref *ref) {
    (*ref->ref_count)--;
    if ((*ref->ref_count) == 0) {
        printf("Test");
        free(ref->ptr);
        free(ref->ref_count);
        ref->ptr = nullptr;
        ref->ref_count = nullptr;
    }
}

struct Ref ref_make(usize type_size) {
    usize *counter = malloc(sizeof(usize));
    *counter = 1;
    return (struct Ref) {
        malloc(type_size),
        counter,
    };
}

struct Ref ref_copy(struct Ref *ref) {
    (*ref->ref_count)++;
    return *ref;
}

struct Ref ref_move(struct Ref *ref) {
    struct Ref const out = *ref;
    ref->ptr = nullptr;
    ref->ref_count = nullptr;
    return out;
}

struct WeakRef weakref_make(struct Ref *ref) {
    return (struct WeakRef) {
        ref->ptr,
        ref->ref_count,
    };
}
struct WeakRef weakref_copy(struct WeakRef *ref) {
    return *ref;
}
struct WeakRef weakref_move(struct WeakRef *ref) {
    struct WeakRef const out = *ref;
    ref->ptr = nullptr;
    ref->ref_count = nullptr;
    return out;
}
struct Ref weakref_lock(struct WeakRef *ref) {
    if (!ref->ref_count || (*ref->ref_count) == 0) return NULL_REF;
    (*ref->ref_count)++;
    return (struct Ref) {
        ref->ptr,
        ref->ref_count,
    };
}

bool allocator_hasFree(Allocator *allocator) {
    return (allocator->interface.free != nullptr && allocator->interface.alignedFree != nullptr);
}
bool allocator_hasRealloc(Allocator *allocator) {
    return (allocator->interface.realloc != nullptr && allocator->interface.alignedRealloc != nullptr);
}

void * allocator_alloc(Allocator *allocator, usize size) {
    return allocator->interface.alloc(allocator->obj, size);
}

void * allocator_alignedAlloc(Allocator *allocator, usize size, usize alignment) {
    return allocator->interface.alignedAlloc(allocator->obj, size, alignment);
}

void allocator_free(Allocator *allocator, void *ptr) {
    return allocator->interface.free(allocator->obj, ptr);
}
void allocator_alignedFree(Allocator *allocator, void *ptr) {
    return allocator->interface.alignedFree(allocator->obj, ptr);
}

void *allocator_realloc(Allocator *allocator, void *ptr, usize old, usize size) {
    return allocator->interface.realloc(allocator->obj, ptr, old, size);
}
void *allocator_alignedRealloc(Allocator *allocator, void *ptr, usize old, usize size, usize alignment) {
    return allocator->interface.alignedRealloc(allocator->obj, ptr, old, size, alignment);
}

void allocator_destroy(Allocator *allocator) {
    return allocator->interface.destroy(allocator->obj);
}

MonotonicAllocator monotonic_new(usize cap) {
    return (MonotonicAllocator) {
        .data = malloc(cap),
        .size = 0,
        .capacity = cap,
    };
}
void *monotonic_alloc(MonotonicAllocator *alloc, usize size) {
    if (alloc->size + size > alloc->capacity) {
        fprintf(stderr, "Arena capacity exceeded.");
        return nullptr;
    }
    void *out = alloc->data + alloc->size;
    alloc->size += size;
    return out;

}

void * monotonic_alignedAlloc(MonotonicAllocator *alloc, usize size, usize alignment) {
    if ((alignment & (alignment - 1)) != 0) {
        fprintf(stderr, "Invalid alignment, must be pow of 2.");
        return nullptr;
    }

    const usize stride = (size + alignment - 1) & ~(alignment - 1);
    if (alloc->size + stride > alloc->capacity) {
        fprintf(stderr, "Arena capacity exceeded.");
        return nullptr;
    }
    void *out = alloc->data + alloc->size;
    intptr aligned = ((intptr)out + alignment - 1) & ~(alignment - 1);
    alloc->size += stride + (aligned - (intptr)out);
    return (void*)aligned;
}

void * monotonic_realloc(MonotonicAllocator *alloc, void *ptr, usize old, usize size) {
    void *out = monotonic_alloc(alloc, size);
    if (!out) return nullptr;
    memcpy(out, ptr, MISSY_MIN(old, size));
    return out;
}

void * monotonic_alignedRealloc(MonotonicAllocator *alloc, void *ptr, usize old, usize size, usize alignment) {
    void *out = monotonic_alignedAlloc(alloc, size, alignment);
    if (!out) return nullptr;
    memcpy(out, ptr, MISSY_MIN(old, size));
    return out;
}

void monotonic_destroy(MonotonicAllocator *alloc) {
    free(alloc->data);
    alloc->data = nullptr;
    alloc->capacity = 0;
    alloc->size = 0;
}

void monotonic_reset(MonotonicAllocator *alloc) {
    alloc->size = 0;
}

Allocator allocator_fromMonotonicAllocator(MonotonicAllocator *alloc) {
    return (Allocator) {
        alloc,
        (AllocFn*)monotonic_alloc,
        (AlignedAllocFn*)monotonic_alignedAlloc,
        nullptr,nullptr,
        (ReallocFn*)monotonic_realloc,
        (AlignedReallocFn*)monotonic_alignedRealloc,
        (DestroyFn*)monotonic_destroy,
    };
}

Mark monotonic_mark(MonotonicAllocator *alloc) {
    return (Mark){alloc, alloc->size};
}

void mark_restore(Mark *mark) {
    if (!mark->alloc) return;
    mark->alloc->size = mark->offset;
    mark->alloc = nullptr;
    mark->offset = 0;
}

// Arena allocator

struct _ArenaAllocatorBlock {
    byte *data, *ptr, *end;
    struct _ArenaAllocatorBlock *next;
};

ArenaAllocator arena_new(usize blockSize) {
    return (ArenaAllocator) {
        .head = nullptr,
        .tail = nullptr,
        .blockSize = blockSize,
    };
}

struct _ArenaAllocatorBlock *_arena_alloc_block(ArenaAllocator *arena, usize size) {
    usize blockSize = size<arena->blockSize?arena->blockSize:size;
    struct _ArenaAllocatorBlock *block = malloc(sizeof(struct _ArenaAllocatorBlock));
    block->data = malloc(blockSize);
    block->end = block->data + blockSize;
    block->ptr = block->data;
    block->next = nullptr;
    return block;
}

void * arena_alloc(ArenaAllocator *arena, usize size) {
    if (!arena->tail || (arena->tail->end - arena->tail->ptr) < size ) {
        struct _ArenaAllocatorBlock *block = _arena_alloc_block(arena, size);

        if (arena->tail) {
            arena->tail->next = block;
        } else {
            arena->head = block;
        }
        arena->tail = block;
    }

    void *out = arena->tail->ptr;
    arena->tail->ptr += size;
    return out;
}

void * arena_alignedAlloc(ArenaAllocator *arena, usize size, usize alignment) {
    if ((alignment & (alignment - 1)) != 0) {
        fprintf(stderr, "Invalid alignment, must be pow of 2.");
        return nullptr;
    }

    if (arena->tail == nullptr) {
        struct _ArenaAllocatorBlock *block = _arena_alloc_block(arena, size + alignment - 1);
        arena->head = arena->tail = block;
    }

    while (1) {
        intptr ptr = (intptr)arena->tail->ptr;
        byte *aligned = (byte*)((ptr + alignment - 1) & ~(alignment - 1));

        if ((usize)(arena->tail->end - aligned) >= size) {
            arena->tail->ptr = aligned + size;
            return aligned;
        }

        struct _ArenaAllocatorBlock *block =
            _arena_alloc_block(arena, size + alignment - 1);

        arena->tail->next = block;
        arena->tail = block;
    }
}

void * arena_realloc(ArenaAllocator *arena, void *ptr, usize old, usize size) {
    void* out = arena_alloc(arena, size);
    if (!out) return nullptr;
    memcpy(out, ptr, MISSY_MIN(old, size));
    return out;
}

void * arena_alignedRealloc(ArenaAllocator *arena, void *ptr, usize old, usize size, usize alignment) {
    void* out = arena_alignedAlloc(arena, size, alignment);
    if (!out) return nullptr;
    memcpy(out, ptr, MISSY_MIN(old, size));
    return out;
}

void arena_destroy(ArenaAllocator *arena) {
    struct _ArenaAllocatorBlock *block = arena->head;
    while (block) {
        struct _ArenaAllocatorBlock *next = block->next;
        free(block->data);
        free(block);
        block = next;
    }
    arena->head = nullptr;
    arena->tail = nullptr;
}

Allocator allocator_fromArenaAllocator(ArenaAllocator *arena) {
    return (Allocator) {
        arena,
        ARENA_ALLOC_IMPL,
    };
}

// Mallocator

Mallocator mallocator_new() {
    return (Mallocator){};
}
void *malloc_alloc(Mallocator *mallocator, usize size) {
    return malloc(size);
}
void *malloc_alignedAlloc(Mallocator *mallocator, usize size, usize alignment) {
    return _aligned_malloc(size, alignment);
}
void *malloc_realloc(Mallocator *mallocator, void *ptr, usize old, usize size) {
    return realloc(ptr, size);
}
void malloc_free(Mallocator *mallocator, void *ptr) {
    free(ptr);
}
void *malloc_alignedRealloc(Mallocator *mallocator, void *ptr, usize old, usize size, usize alignment) {
    return _aligned_realloc(ptr, size, alignment);
}
void malloc_alignedFree(Mallocator *mallocator, void *ptr) {
    _aligned_free(ptr);
}
void malloc_destroy(Mallocator *mallocator) {}

Allocator allocator_fromMallocator(Mallocator *mallocator) {
    return (Allocator) {
        mallocator,
        MALLOCATOR_IMPL,
    };
}


