#include <missy/array.h>

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

Array _array_new(usize capacity, const usize item_size, const usize item_align) {
    return _array_new_ex(&GlobalMallocAllocator, capacity, item_size, item_align);
}

Array _array_new_ex(Allocator *alloc, usize capacity, const usize item_size, const usize item_align) {
    const usize stride = (item_size + item_align - 1) & ~(item_align - 1);
    return (Array) {
        alloc,
        allocator_alignedAlloc(alloc,capacity * stride, item_align),
        0,
        capacity,
        item_size, item_align, stride
    };
}

Array array_from(const void *data, usize len, const usize item_size, const usize item_align) {
    return array_from_ex(&GlobalMallocAllocator, data, len, item_size, item_align);
}

Array array_from_ex(Allocator *alloc, const void *data, usize len, const usize item_size,
    const usize item_align) {
    const usize stride = (item_size + item_align - 1) & ~(item_align - 1);
    void *arrayData = allocator_alignedAlloc(alloc, len * stride, item_align);
    if (!arrayData) return (Array){0};
    memcpy(arrayData, data, len * stride);
    return (Array) {alloc, arrayData, len, len, item_size, item_align, stride};
}

Array array_from_slice(Slice *slice) {
    array_from_slice_ex(&GlobalMallocAllocator, slice);
}

Array array_from_slice_ex(Allocator *alloc, Slice *slice) {
    Array out = _array_new_ex(alloc, slice->len, slice->stride, slice->align);
    memcpy(out.data, slice->ptr, slice->len * slice->stride);
    return out;
}

void array_destroy(Array *array) {
    if (!array) return;
    if (!array->data) return;
    if (!array->alloc) return;
    if (allocator_hasFree(array->alloc))
        allocator_alignedFree(array->alloc, array->data);
    array->data = nullptr;
    array->capacity = 0;
    array->len = 0;
}

Array array_clone(Array *array) {
    return array_clone_ex(array->alloc, array);
}

Array array_clone_ex(Allocator *alloc, Array *array) {
    Array out = _array_new_ex(alloc, array->capacity, array->item_size, array->item_align);
    memcpy(out.data, array->data, array->stride * array->len);
    out.len = array->len;
    return out;
}

Slice array_slice(Array *array, usize start, usize end) {
    return _slice_new(array->data + start, end - start, array->item_size, array->item_align);
}

void _internal_array_realloc(Array *array, usize new_capacity) {
    if (new_capacity <= array->capacity) return;
    if (!array->data || !array->alloc) return;
    if (!allocator_hasRealloc(array->alloc)) {
        fprintf(stderr, "Array allocator out of memory.");
        return;
    }
    array->data = allocator_alignedRealloc(array->alloc, array->data, array->capacity,new_capacity * array->stride, array->item_align);
    array->capacity = new_capacity;
}

void array_push(Array *array, void *element) {
    if (array->len == array->capacity) {
        _internal_array_realloc(array, array->capacity * 2);
    }
    memcpy(array->data + array->len * array->stride, element, array->item_size);
    array->len++;
}
void *array_pop(Array *array) {
    if (array->len == 0) return nullptr;
    array->len--;
    return array->data + array->len * array->stride;
}
void *array_get(Array *array, usize index) {
    if (index >= array->len) {
        fprintf(stderr, "Index out of bounds: %d\n", index);
        return nullptr;
    }
    return array->data + index * array->stride;
}
void array_set(Array *array, usize index, void *element) {
    if (index >= array->len) {
        const usize newcap = ceil(index / array->capacity);
        _internal_array_realloc(array, newcap * array->capacity);
    }
    memcpy(array->data + index * array->stride, element, array->item_size);
}
void array_insert(Array *array, usize index, void *element) {
    if (index >= array->len) {
        fprintf(stderr, "Index out of bounds: %d\n", index);
        return;
    }
    _internal_array_realloc(array, array->capacity * 2);
    memmove(array->data + (index + 1) * array->item_size, array->data + index * array->item_size, (array->len - index) * array->item_size);
    memcpy(array->data + index * array->item_size, element, array->item_size);
    array->len++;
}
void array_clear(Array *array) {
    array->len = 0;
}

void array_swap(Array *array, usize index1, usize index2) {
    if (index1 == index2) return;
    if (index1 >= array->len || index2 >= array->len) {
        fprintf(stderr, "Index out of bounds: %d, %d\n", index1, index2);
        return;
    }
    byte tmp[array->item_size];
    memcpy(tmp, array->data + index1 * array->stride, array->item_size);
    memcpy(array->data + index1 * array->stride, array->data + index2 * array->stride, array->item_size);
    memcpy(array->data + index2 * array->stride, tmp, array->item_size);
}

void array_remove(Array *array, usize index) {
    if (index >= array->len) {
        fprintf(stderr, "Index out of bounds: %d\n", index);
        return;
    }
    memmove(array->data + index * array->stride, array->data + (index + 1) * array->stride, (array->len - index - 1) * array->stride);
    array->len--;
}
void array_swapback(Array *array, usize index) {
    if (index >= array->len) {
        fprintf(stderr, "Index out of bounds: %d\n", index);
        return;
    }
    memmove(array->data + index * array->stride, array->data + (array->len - 1) * array->stride, array->item_size);
    array->len--;
}

Array array_concat(Array *array1, Array *array2) {
    return array_concat_ex(array1->alloc, array1, array2);
}

Array array_concat_ex(Allocator *alloc, Array *array1, Array *array2) {
    if (!array1 || !array2) return array1 ? *array1 : *array2;
    if (array1->item_size != array2->item_size || array1->item_align != array2->item_align) {
        fprintf(stderr, "Cannot concatenate arrays of different types.");
        return (Array){0};
    }
    Array out = _array_new_ex(alloc, array1->len + array2->len, array1->item_size, array1->item_align);
    memcpy(out.data, array1->data, array1->len * array1->stride);
    memcpy(out.data + array1->len * array1->stride, array2->data, array2->len * array2->stride);
    out.len = array1->len + array2->len;
    return out;
}

Array array_map(Array *array, const usize item_size, const usize item_align, MISSY_CLOSURE(void *, fn, const void *)) {
    return array_map_ex(array->alloc, array, item_size, item_align, fn);
}

Array array_map_ex(Allocator *alloc, Array *array, const usize item_size, const usize item_align,
    MISSY_CLOSURE(void *, fn, const void *)) {
    Array out = _array_new_ex(alloc, array->len, item_size, item_align);
    for (usize i = 0; i < array->len; ++i)
        array_push(&out, fn(array_get(array, i)));
    return out;
}

Array array_filter(Array *array, MISSY_CLOSURE(bool, fn, const void *)) {
    array_filter_ex(array->alloc, array, fn);
}

Array array_filter_ex(Allocator *alloc, Array *array, MISSY_CLOSURE(bool, fn, const void *)) {
    Array out = _array_new_ex(alloc, array->len, array->item_size, array->item_align);
    for (usize i = 0; i < array->len; ++i)
        if (fn(array_get(array, i)))
            array_push(&out, array_get(array, i));
    return out;
}

size _internal_array_sort_partition(Array *array, size start, size end, MISSY_CLOSURE(int, fn, const void *, const void *)) {
    byte p[array->item_size];
    memcpy(p, array_get(array, start), array->item_size);
    size i = start, j = end;

    while (i < j) {
        while (i <= end - 1 && fn(array_get(array, i), p) <= 0) i++;
        while (j >= start + 1 && fn(array_get(array, j), p) > 0) j--;
        if (i < j) {
            array_swap(array, i, j);
        }
    }
    array_swap(array, start, j);
    return j;
}

void _internal_array_qsort(Array *array, size start, size end, MISSY_CLOSURE(int, fn, const void *, const void *)) {
    if (start >= end) return;

    size p = _internal_array_sort_partition(array, start, end, fn);

    _internal_array_qsort(array, start, p-1, fn);
    _internal_array_qsort(array, p + 1, end, fn);
}

void array_sort(Array *array, MISSY_CLOSURE(int, fn, const void *, const void *)) {
    if (array->len <= 1) return;
#if __has_extension(blocks)
    _internal_array_qsort(array, 0, array->len - 1, fn);
#else
    qsort(array->data, array->len, array->item_size, fn);
#endif
}

void array_forEach(Array *array, MISSY_CLOSURE(void, fn, void *, usize)) {
    for (usize i = 0; i < array->len; ++i)
        fn(array_get(array, i), i);
}

void array_forEachPop(Array *array, MISSY_CLOSURE(void, fn, void *)) {
    while (array->len > 0)
        fn(array_pop(array));
}

void array_shuffle(Array *array, Random *rng) {
    for (usize i = 0; i < array->len; ++i) {
        usize j = (int64)random_float64Range(rng, 0, array->len-1);
        array_swap(array, i, j);
    }
}

void *array_choice(Array *array, Random *rng) {
    if (array->len == 0) return nullptr;
    usize idx = random_float64Range(rng, 0, array->len-1);
    return array_get(array, idx);
}
void *array_weightedChoice(Array *array, Random *rng, MISSY_CLOSURE(float, fn, void *, usize)) {
    if (array->len == 0) return nullptr;
    float t = 0;
    for (usize i = 0; i < array->len; ++i) {
        t += fn(array_get(array, i), i);
    }
    if (t == 0) return nullptr;

    float r = random_float(rng);
    for (usize i = 0; i < array->len; ++i) {
        void *item = array_get(array, i);
        float w = fn(item, i);
        if (r < w) return item;
        r -= w;
    }
    return array_get(array, array->len - 1);
}