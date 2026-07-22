#pragma once

#include <stdalign.h>
#include "macro_utils.h"
#include "types.h"
#include "memory.h"

#ifndef HASHTABLE_HASH_FN_PREFIX
#define HASHTABLE_HASH_FN_PREFIX
#endif
#ifndef HASHTABLE_HASH_FN_SUFFIX
#define HASHTABLE_HASH_FN_SUFFIX _hash
#endif

#define HASHTABLE_HASH_FN_INNER(Prefix, Type, Suffix) MISSY_CONCAT(Prefix, MISSY_CONCAT(Type, Suffix))
#define HASHTABLE_HASH_FN(Type) HASHTABLE_HASH_FN_INNER(HASHTABLE_HASH_FN_PREFIX, Type, HASHTABLE_HASH_FN_SUFFIX)

#ifndef HASHTABLE_COMPARE_FN_PREFIX
#define HASHTABLE_COMPARE_FN_PREFIX
#endif
#ifndef HASHTABLE_COMPARE_FN_SUFFIX
#define HASHTABLE_COMPARE_FN_SUFFIX _compare
#endif

#define HASHTABLE_COMPARE_FN_INNER(Prefix, Type, Suffix) MISSY_CONCAT(Prefix, MISSY_CONCAT(Type, Suffix))
#define HASHTABLE_COMPARE_FN(Type) HASHTABLE_COMPARE_FN_INNER(HASHTABLE_COMPARE_FN_PREFIX,Type,HASHTABLE_COMPARE_FN_SUFFIX)

typedef uint32 (*HashtableHashFunctionPtr)(void *);

typedef bool (*HashtableCompareFunctionPtr)(void *, void *);

typedef struct HashTable {
    Allocator *alloc;
    ubyte *kvpool;
    size *buckets, *kvnextpool;
    usize nbuckets, poolcap, len, pairsize, pairalign;

    HashtableHashFunctionPtr hashptr;
    HashtableCompareFunctionPtr compareptr;
} HashTable;

#define SmartHashTable HashTable destructor(hashtable_destroy)

HashTable _hashtable_new(
    usize buckets,
    usize pair_size,
    usize pair_align,
    HashtableHashFunctionPtr hash_fn,
    HashtableCompareFunctionPtr compare_fn
    );
#define hashtable_new(Type, Buckets) _hashtable_new(Buckets, sizeof(Type), alignof(Type), HASHTABLE_HASH_FN(Type), HASHTABLE_COMPARE_FN(Type))

HashTable _hashtable_new_ex(
    Allocator *alloc,
    usize buckets,
    usize pair_size,
    usize pair_align,
    HashtableHashFunctionPtr hash_fn,
    HashtableCompareFunctionPtr compare_fn
);
#define hashtable_new_ex(Type, Buckets, Alloca) _hashtable_new_ex(Alloca, Buckets, sizeof(Type), alignof(Type), HASHTABLE_HASH_FN(Type), HASHTABLE_COMPARE_FN(Type))

void hashtable_destroy(HashTable *hashtable);

void *hashtable_put(HashTable *hashtable, void *pair);
void *hashtable_get(HashTable *hashtable, void *key);
void hashtable_remove(HashTable *hashtable, void *key);

HashTable hashtable_clone(HashTable *hashtable);
HashTable hashtable_clone_ex(Allocator *alloc, HashTable *hashtable);

void hashtable_forEach(const HashTable *hashtable, MISSY_CLOSURE(void, fn, const void *));