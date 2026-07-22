#include <missy/slice.h>

#include <stdio.h>

Slice _slice_new(void *ptr, usize len, usize stride, usize align) {
    return (Slice) {ptr, len, stride, align};
}

void * slice_get(const Slice *slice, usize index) {
    if (index >= slice->len){
        fprintf(stderr, "Slice index out of bound.");
        return nullptr;
    }
    return MISSY_GET_PTR_IDX(slice->ptr, index, slice->stride);
}

void slice_forEach(const Slice *slice, MISSY_CLOSURE(void, fn, void *, usize)) {
    for (usize i=0;i<slice->len;++i)
        fn(MISSY_GET_PTR_IDX(slice->ptr, i, slice->stride), i);
}
