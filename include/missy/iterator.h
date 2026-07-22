#pragma once
#include "array.h"
#include "hashtable.h"
#include "string.h"

struct Iterator;

typedef struct IteratorInterface {
    void *(*next)(struct Iterator *self);
    bool (*has_next)(struct Iterator *self);
    void (*reset)(struct Iterator *self);
    void (*destroy)(struct Iterator *self);
} IteratorInterface;

typedef struct Iterator {
    void *obj;
    void *state;
    IteratorInterface interface;
} Iterator;

#define SmartIterator Iterator destructor(iterator_destroy)

void *iterator_next(Iterator *iterator);
bool iterator_hasNext(Iterator *iterator);
void iterator_forEach(Iterator *iterator, MISSY_CLOSURE(void, fn, void *));
void iterator_reset(Iterator *iterator);
void iterator_destroy(Iterator *iterator);

//void Iterator_filter(Iterator *iterator, MISSY_CLOSURE(bool, fn, void *));
//void Iterator_map(Iterator *iterator, MISSY_CLOSURE(void *, fn, void *));

/*
 *      SLICE ITERATOR
 */

Iterator slice_toIter(Slice *slice);

/*
 *      ARRAY ITERATOR
 */

Iterator array_toIter(Array *array);

Array iterator_collect(Iterator *iterator);
Array iterator_collect_ex(Allocator *alloc, Iterator *iterator);

/*
 *      HASHTABLE ITERATOR
 */

Iterator hashtable_toIter(HashTable *hashtable);

/*
 *      STRING ITER
 */

Iterator string_toIter(String *string);