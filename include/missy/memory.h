#pragma once

#include <stdlib.h>

#include "macro_utils.h"
#include "types.h"

// Move a smart void* pointer variable, prevents cleanup from hapening.
void *smart_move(void **ptr);

// Ref

struct Ref;

void ref_free(struct Ref *ref);
struct Ref ref_make(usize type_size);
struct Ref ref_copy(struct Ref *ref);
struct Ref ref_move(struct Ref *ref);

typedef struct Ref {
    void *ptr;
    usize *ref_count;
} Ref;
constexpr Ref NULL_REF = (Ref) {nullptr, nullptr};

#define SmartRef Ref destructor(ref_free)

struct WeakRef;

struct WeakRef weakref_make(struct Ref *ref);
struct WeakRef weakref_copy(struct WeakRef *ref);
struct WeakRef weakref_move(struct WeakRef *ref);
struct Ref weakref_lock(struct WeakRef *ref);

typedef struct WeakRef {
    void *ptr;
    usize *ref_count;
} WeakRef;

// Generic allocator interface
typedef void *(AllocFn)(void *obj, usize size);
typedef void *(AlignedAllocFn)(void *obj, usize size, usize alignment);
typedef void (FreeFn)(void *obj, void *ptr);
typedef void (AlignedFreeFn)(void *obj, void *ptr);
typedef void *(ReallocFn)(void *obj, void *ptr, usize old,usize size);
typedef void *(AlignedReallocFn)(void *obj, void *ptr, usize old, usize size, usize alignment);
typedef void (DestroyFn)(void *obj);
typedef struct AllocatorInterface {

    AllocFn *alloc;
    AlignedAllocFn *alignedAlloc;

    FreeFn *free;
    AlignedFreeFn *alignedFree;

    ReallocFn *realloc;
    AlignedReallocFn *alignedRealloc;

    DestroyFn *destroy;
}AllocatorInterface;

typedef struct Allocator {
    void *obj;
    struct AllocatorInterface interface;
} Allocator;

#define SmartAllocator Allocator destructor(allocator_destroy)

bool allocator_hasFree(Allocator *allocator);
bool allocator_hasRealloc(Allocator *allocator);

void *allocator_alloc(Allocator *allocator, usize size);
void *allocator_alignedAlloc(Allocator *allocator, usize size, usize alignment);

void allocator_free(Allocator *allocator, void *ptr);
void allocator_alignedFree(Allocator *allocator, void *ptr);

void *allocator_realloc(Allocator *allocator, void *ptr, usize old, usize size);
void *allocator_alignedRealloc(Allocator *allocator, void *ptr, usize old, usize size, usize alignment);

void allocator_destroy(Allocator *allocator);

#define allocator_push(Alloc, Type) ((Type*)allocator_alignedAlloc(Alloc, sizeof(Type), alignof(Type)))
#define allocator_array(Alloc, Type, Size) ((Type*)allocator_alignedAlloc(Alloc, sizeof(Type) * Size, alignof(Type)))

typedef struct MonotonicAllocator {
    byte *data;
    usize size;
    usize capacity;
} MonotonicAllocator;

#define SmartMonotonicAllocator MonotonicAllocator destructor(monotonic_destroy)

MonotonicAllocator monotonic_new(usize cap);
void *monotonic_alloc(MonotonicAllocator *alloc, usize size);
void *monotonic_alignedAlloc(MonotonicAllocator *alloc, usize size, usize alignment);
void *monotonic_realloc(MonotonicAllocator *alloc, void *ptr, usize old, usize size);
void *monotonic_alignedRealloc(MonotonicAllocator *alloc, void *ptr, usize old, usize size, usize alignment);
void monotonic_destroy(MonotonicAllocator *alloc);
void monotonic_reset(MonotonicAllocator *alloc);
Allocator allocator_fromMonotonicAllocator(MonotonicAllocator *alloc);

#define monotonic_push(Alloc, Type) ((Type*)monotonic_alignedAlloc(Alloc, sizeof(Type), alignof(Type)))
#define monotonic_array(Alloc, Type, Size) ((Type*)monotonic_alignedAlloc(Alloc, sizeof(Type) * Size, alignof(Type)))

typedef struct Mark {
    MonotonicAllocator *alloc;
    usize offset;
} Mark;

#define SmartMark Mark destructor(mark_restore)

Mark monotonic_mark(MonotonicAllocator *alloc);
void mark_restore(Mark *mark);

struct _ArenaAllocatorBlock;
typedef struct ArenaAllocator {
    struct _ArenaAllocatorBlock *head, *tail;
    usize blockSize;
} ArenaAllocator;

#define SmartArenaAllocator ArenaAllocator destructor(arena_destroy)

ArenaAllocator arena_new(usize blockSize);
void *arena_alloc(ArenaAllocator *arena, usize size);
void *arena_alignedAlloc(ArenaAllocator *arena, usize size, usize alignment);
void *arena_realloc(ArenaAllocator *arena, void *ptr, usize old, usize size);
void *arena_alignedRealloc(ArenaAllocator *arena, void *ptr, usize old, usize size, usize alignment);
void arena_destroy(ArenaAllocator *arena);

static const struct AllocatorInterface ARENA_ALLOC_IMPL = {
    (AllocFn*)arena_alloc,
    (AlignedAllocFn*)arena_alignedAlloc,
    nullptr,
    nullptr,
    (ReallocFn*)arena_realloc,
    (AlignedReallocFn*)arena_alignedRealloc,
    (DestroyFn*)arena_destroy,
};
Allocator allocator_fromArenaAllocator(ArenaAllocator *arena);

#define arena_push(Alloc, Type) ((Type*)arena_alignedAlloc(Alloc, sizeof(Type), alignof(Type)))
#define arena_array(Alloc, Type, Size) ((Type*)arena_alignedAlloc(Alloc, sizeof(Type) * Size, alignof(Type)))

// Mallocator
// allocates memory with malloc from missy's Allocator interface

typedef struct Mallocator {} Mallocator;

#define SmartMallocator Mallocator destructor(malloc_destroy)

Mallocator mallocator_new();
void *malloc_alloc(Mallocator *mallocator, usize size);
void *malloc_alignedAlloc(Mallocator *mallocator, usize size, usize alignment);
void *malloc_realloc(Mallocator *mallocator, void *ptr, usize old, usize size);
void malloc_free(Mallocator *mallocator, void *ptr);
void *malloc_alignedRealloc(Mallocator *mallocator, void *ptr, usize old, usize size, usize alignment);
void malloc_alignedFree(Mallocator *mallocator, void *ptr);
void malloc_destroy(Mallocator *mallocator);

static const struct AllocatorInterface MALLOCATOR_IMPL = {
    (AllocFn*)malloc_alloc,
    (AlignedAllocFn*)malloc_alignedAlloc,
    (FreeFn*)malloc_free,
    (AlignedFreeFn*)malloc_alignedFree,
    (ReallocFn*)malloc_realloc,
    (AlignedReallocFn*)malloc_alignedRealloc,
    (DestroyFn*)arena_destroy,
};
Allocator allocator_fromMallocator(Mallocator *mallocator);

#define mallocator_push(Alloc, Type) ((Type*)malloc_alignedAlloc(Alloc, sizeof(Type), alignof(Type)))
#define mallocator_array(Alloc, Type, Size) ((Type*)malloc_alignedAlloc(Alloc, sizeof(Type) * Size, alignof(Type)))

static Mallocator GlobalMallocator = {};
static const Allocator GlobalMallocAllocator = {&GlobalMallocator, MALLOCATOR_IMPL};

typedef struct ProxyAllocator {} ProxyAllocator;