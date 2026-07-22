#include <missy/iterator.h>

void *iterator_next(Iterator *iterator) {
    return iterator->interface.next(iterator);
}
bool iterator_hasNext(Iterator *iterator) {
    return iterator->interface.has_next(iterator);
}

void iterator_forEach(Iterator *iterator, MISSY_CLOSURE(void, fn, void *)) {
    if (!iterator) return;
    while (iterator_hasNext(iterator)) {
        fn(iterator_next(iterator));
    }
}

void iterator_reset(Iterator *iterator) {
    if (!iterator->interface.reset) return;
    iterator->interface.reset(iterator);
}

void iterator_destroy(Iterator *iterator) {
    if (!iterator->interface.destroy) return;
    iterator->interface.destroy(iterator);
}

/*
 *      SLICE ITERATOR
 */

void *IteratorSlice_next(Iterator *iterator) {
    const Slice *slice = (Slice*)iterator->obj;
    void *out = iterator->state;
    iterator->state = (ubyte*)iterator->state + slice->stride;
    return out;
}
bool IteratorSlice_hasNext(Iterator *iterator) {
    const Slice *slice = (Slice*)iterator->obj;
    return (byte*)iterator->state < slice->ptr + slice->len * slice->stride;
}

void IteratorSlice_reset(Iterator *iterator) {
    const Slice *slice = (Slice*)iterator->obj;
    iterator->state = slice->ptr;
}

Iterator slice_toIter(Slice *slice) {
    return (Iterator){
        .obj = slice,
        .state = slice->ptr,
        .interface = (IteratorInterface) {
            .next = &IteratorSlice_next,
            .has_next = &IteratorSlice_hasNext,
            .reset = &IteratorSlice_reset,
            .destroy = nullptr,
        }
    };
}

/*
 *      ARRAY ITERATOR
 */

void *IteratorArray_next(Iterator *iterator) {
    const Array *array = (Array*)iterator->obj;
    void *out = iterator->state;
    iterator->state = (ubyte*)iterator->state + array->item_size;
    return out;
}
bool IteratorArray_hasNext(Iterator *iterator) {
    const Array *array = (Array*)iterator->obj;
    return (byte*)iterator->state < array->data + array->len * array->item_size;
}

void IteratorArray_reset(Iterator *iterator) {
    const Array *array = (Array*)iterator->obj;
    iterator->state = array->data;
}

Iterator array_toIter(Array *array) {
    return (Iterator){
        .obj = array,
        .state = array->data,
        .interface = (IteratorInterface) {
            .next = &IteratorArray_next,
            .has_next = &IteratorArray_hasNext,
            .reset = &IteratorArray_reset,
            .destroy = nullptr,
        },
    };
}

Array iterator_collect(Iterator *iterator) {
    return iterator_collect_ex(&GlobalMallocAllocator, iterator);
}

Array iterator_collect_ex(Allocator *alloc, Iterator *iterator) {
    Array out = array_new_ex(alloc, 32, void*);
    while (iterator_hasNext(iterator)) {
        array_push(&out, iterator_next(iterator));
    }
    return out;
}

// Hashtable

void *IteratorHashtable_next(Iterator *iterator) {
    const HashTable *hashtable = (HashTable*)iterator->obj;
    void *out = iterator->state;
    iterator->state = (ubyte*)iterator->state + hashtable->pairsize;
    return out;
}
bool IteratorHashtable_hasNext(Iterator *iterator) {
    const HashTable *hashtable = (HashTable*)iterator->obj;
    return (byte*)iterator->state < MISSY_GET_PTR_IDX(hashtable->kvpool, hashtable->len, hashtable->pairsize);
}

void IteratorHashtable_reset(Iterator *iterator) {
    const HashTable *hashtable = (HashTable*)iterator->obj;
    iterator->state = hashtable->kvpool;
}

Iterator hashtable_toIter(HashTable *hashtable) {
    return (Iterator){
        .obj = hashtable,
        .state = hashtable->kvpool,
        .interface = (IteratorInterface) {
            .next = &IteratorHashtable_next,
            .has_next = &IteratorHashtable_hasNext,
            .reset = &IteratorHashtable_reset,
            .destroy = nullptr,
        }
    };
}

// String

void * IteratorString_next(Iterator *iterator) {
    void *out = iterator->state;
    iterator->state = (ubyte*)iterator->state + sizeof(char);
    return out;
}

bool IteratorString_hasNext(Iterator *iterator) {
    const String *string = (String*)iterator->obj;
    return (char*)iterator->state < string->c_str + string->len;
}

void IteratorString_reset(Iterator *iterator) {
    const String *string = (String*)iterator->obj;
    iterator->state = string->c_str;
}

Iterator string_toIter(String *string) {
    return (Iterator){
        .obj = string,
        .state = string->c_str,
        .interface = (IteratorInterface) {
            .next = &IteratorString_next,
            .has_next = &IteratorString_hasNext,
            .reset = &IteratorString_reset,
            .destroy = nullptr,
        },
    };
}
