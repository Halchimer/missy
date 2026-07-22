#pragma once

#include "memory.h"
#include "random.h"
#include "types.h"
#include "slice.h"

typedef struct Array {
    Allocator *alloc;
    ubyte *data;
    usize len;
    usize capacity;
    const usize item_size, item_align, stride;
} Array;

#define SmartArray Array destructor(array_destroy)

Array _array_new(usize capacity, const usize item_size, const usize item_align);
#define array_new(Cap, Type) _array_new(Cap, sizeof(Type), alignof(Type))

Array _array_new_ex(Allocator *alloc, usize capacity, const usize item_size, const usize item_align);
#define array_new_ex(Alloc, Cap, Type) _array_new_ex(Alloc, Cap, sizeof(Type), alignof(Type))

Array array_from(const void *data, usize len, const usize item_size, const usize item_align);
Array array_from_ex(Allocator *alloc, const void *data, usize len, const usize item_size, const usize item_align);
Array array_from_slice(Slice *slice);
Array array_from_slice_ex(Allocator *alloc, Slice *slice);
void array_destroy(Array *array);

Array array_clone(Array *array);
Array array_clone_ex(Allocator *alloc, Array *array);
Slice array_slice(Array *array, usize start, usize end);
void array_push(Array *array, void *element);
void *array_pop(Array *array);
void *array_get(Array *array, usize index);
void array_set(Array *array, usize index, void *element);
void array_insert(Array *array, usize index, void *element);
void array_clear(Array *array);
void array_swap(Array *array, usize index1, usize index2);

void array_remove(Array *array, usize index);
void array_swapback(Array *array, usize index);

Array array_concat(Array *array1, Array *array2);
Array array_concat_ex(Allocator *alloc, Array *array1, Array *array2);

Array array_map(Array *array, const usize item_size, const usize item_align, MISSY_CLOSURE(void *, fn, const void *));
Array array_map_ex(Allocator *alloc, Array *array, const usize item_size, const usize item_align, MISSY_CLOSURE(void *, fn, const void *));
Array array_filter(Array *array, MISSY_CLOSURE(bool, fn, const void *));
Array array_filter_ex(Allocator *alloc, Array *array, MISSY_CLOSURE(bool, fn, const void *));
void array_sort(Array *array, MISSY_CLOSURE(int, fn, const void *, const void *));

void array_forEach(Array *array, MISSY_CLOSURE(void, fn, void *, usize));
void array_forEachPop(Array *array, MISSY_CLOSURE(void, fn, void *));

void array_shuffle(Array *array, Random *rng);
void *array_choice(Array *array, Random *rng);
void *array_weightedChoice(Array *array, Random *rng, MISSY_CLOSURE(float, fn, void *, usize));