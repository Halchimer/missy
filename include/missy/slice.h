#pragma once

#include "macro_utils.h"
#include "types.h"

// A Slice view data structure
typedef struct Slice {
    ubyte *ptr;
    usize len, stride, align;
} Slice;

Slice _slice_new(void *ptr, usize len, usize stride, usize align);
#define slice_new(Type, Ptr, Len) _slice_new( (Ptr), (Len), sizeof(Type), alignof(Type) ))

void *slice_get(const Slice *slice, usize index);

void slice_forEach(const Slice *slice, MISSY_CLOSURE(void, fn, void *, usize));