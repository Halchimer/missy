#include <missy/hashtable.h>

#include <stdio.h>
#include <string.h>

HashTable _hashtable_new(
    usize buckets,
    usize pair_size,
    usize pair_align,
    HashtableHashFunctionPtr hash_fn,
    HashtableCompareFunctionPtr compare_fn
    ) {
    return _hashtable_new_ex(&GlobalMallocAllocator, buckets, pair_size, pair_align, hash_fn, compare_fn);
}

HashTable _hashtable_new_ex(
    Allocator *alloc,
    usize buckets,
    usize pair_size,
    usize pair_align,
    HashtableHashFunctionPtr hash_fn,
    HashtableCompareFunctionPtr compare_fn
) {
    HashTable out = {0};
    out.alloc = alloc;
    out.nbuckets = buckets;
    out.poolcap = buckets;
    out.pairsize = pair_size;
    out.pairalign = pair_align;
    out.hashptr = hash_fn;
    out.compareptr = compare_fn;
    out.kvpool = allocator_alignedAlloc(out.alloc, out.poolcap * pair_size, pair_align);
    out.kvnextpool = allocator_alloc(out.alloc, out.poolcap * sizeof(size));
    memset(out.kvnextpool, -1, out.poolcap * sizeof(size));
    out.buckets = allocator_alloc(out.alloc, out.nbuckets * sizeof(usize));
    memset(out.buckets, -1, out.nbuckets * sizeof(usize));
    return out;
}

void hashtable_destroy(HashTable *hashtable) {
    if (!allocator_hasFree(hashtable->alloc)) return;

    allocator_alignedFree(hashtable->alloc, hashtable->kvpool);
    allocator_free(hashtable->alloc, hashtable->kvnextpool);
    allocator_free(hashtable->alloc, hashtable->buckets);
}

void *hashtable_put(HashTable *hashtable, void *pair) {
    uint32 idx = hashtable->hashptr(pair) % hashtable->nbuckets;

    size current = hashtable->buckets[idx];

    while (current >= 0) {
        void *existing = MISSY_GET_PTR_IDX(
            hashtable->kvpool,
            current,
            hashtable->pairsize
        );

        if (hashtable->compareptr(pair, existing)) {
            memcpy(existing, pair, hashtable->pairsize);
            return existing;
        }

        current = hashtable->kvnextpool[current];
    }

    size pairidx = hashtable->len;

    if (hashtable->len < 0) {
        fprintf(stderr, "Hashmap size overflow.");
        return nullptr;
    }

    if (pairidx >= hashtable->poolcap) {
        size old_poolcap = hashtable->poolcap;

        if (old_poolcap > (SIZE_MAX / 2)) {
            fprintf(stderr, "Hashmap new pool capacity exceeds maximum pool capacity.");
            return nullptr;
        }

        size new_poolcap = old_poolcap * 2;

        if (!allocator_hasRealloc(hashtable->alloc)) {
            fprintf(stderr, "Hashmap allocator out of memory.");
            return nullptr;
        }

        if (new_poolcap > SIZE_MAX / hashtable->pairsize ||
            new_poolcap > SIZE_MAX / sizeof(size)) {
            fprintf(stderr, "Hashmap new pool capacity too big, variable overflows.");
            return nullptr;
        }

        void *newkvpool = allocator_alignedRealloc(
            hashtable->alloc,
            hashtable->kvpool,
            old_poolcap * hashtable->pairsize,
            new_poolcap * hashtable->pairsize,
            hashtable->pairalign
        );

        void *newkvnextpool = allocator_realloc(
            hashtable->alloc,
            hashtable->kvnextpool,
            old_poolcap * sizeof(size),
            new_poolcap * sizeof(size)
        );

        if (newkvpool == nullptr || newkvnextpool == nullptr) {
            fprintf(stderr, "Hashmap reallocation failed.");
            return nullptr;
        }

        hashtable->poolcap = new_poolcap;
        hashtable->kvpool = newkvpool;
        hashtable->kvnextpool = newkvnextpool;

        memset(
            hashtable->kvnextpool + old_poolcap,
            -1,
            (hashtable->poolcap - old_poolcap) * sizeof(size)
        );
    }

    hashtable->len++;

    memcpy(
        (char *)hashtable->kvpool + pairidx * hashtable->pairsize,
        pair,
        hashtable->pairsize
    );

    if (hashtable->buckets[idx] < 0) {
        hashtable->buckets[idx] = pairidx;
    }
    else {
        size next = hashtable->buckets[idx];
        size last = next;

        while (next >= 0) {
            last = next;
            next = hashtable->kvnextpool[next];
        }

        hashtable->kvnextpool[last] = pairidx;
    }

    hashtable->kvnextpool[pairidx] = -1;

    return (char *)hashtable->kvpool + pairidx * hashtable->pairsize;
}
void *hashtable_get(HashTable *hashtable, void *key) {
    uint32 idx = hashtable->hashptr(key) % hashtable->nbuckets;
    size pairidx = hashtable->buckets[idx];
    while (pairidx >= 0) {
        void *pair = MISSY_GET_PTR_IDX(hashtable->kvpool, pairidx, hashtable->pairsize);
        if (hashtable->compareptr(key, pair)) return pair;
        pairidx = hashtable->kvnextpool[pairidx];
    }
    return nullptr;
}
void hashtable_remove(HashTable *hashtable, void *key) {
    uint32 idx = hashtable->hashptr(key) % hashtable->nbuckets;
    size pairidx = hashtable->buckets[idx];
    size prev = -1;

    while (pairidx >= 0) {
        void *pair = MISSY_GET_PTR_IDX(hashtable->kvpool, pairidx, hashtable->pairsize);
        if (hashtable->compareptr(key, pair)) break;
        prev = pairidx;
        pairidx = hashtable->kvnextpool[pairidx];
    }
    if (pairidx < 0) return;

    size lastidx = hashtable->len - 1;

    if (prev >= 0)
        hashtable->kvnextpool[prev] = hashtable->kvnextpool[pairidx];
    else
        hashtable->buckets[idx] = hashtable->kvnextpool[pairidx];

    if (pairidx != lastidx) {
        void *lastpair = MISSY_GET_PTR_IDX(hashtable->kvpool, lastidx, hashtable->pairsize);

        uint32 lastbucket = hashtable->hashptr(lastpair) % hashtable->nbuckets;

        size lastprev = -1;
        size current = hashtable->buckets[lastbucket];

        while (current != lastidx) {
            lastprev = current;
            current = hashtable->kvnextpool[current];
        }

        if (lastprev >= 0)
            hashtable->kvnextpool[lastprev] = pairidx;
        else
            hashtable->buckets[lastbucket] = pairidx;

        void *dst = MISSY_GET_PTR_IDX(hashtable->kvpool, pairidx, hashtable->pairsize);

        memcpy(dst, lastpair, hashtable->pairsize);

        hashtable->kvnextpool[pairidx] = hashtable->kvnextpool[lastidx];
    }
    hashtable->len--;
}

HashTable hashtable_clone(HashTable *hashtable) {
    return hashtable_clone_ex(hashtable->alloc, hashtable);
}

HashTable hashtable_clone_ex(Allocator *alloc, HashTable *hashtable) {
    HashTable out = _hashtable_new_ex(alloc, hashtable->nbuckets, hashtable->pairsize, hashtable->pairalign, hashtable->hashptr, hashtable->compareptr);
    memcpy(out.kvpool, hashtable->kvpool, hashtable->poolcap * hashtable->pairsize);
    memcpy(out.kvnextpool, hashtable->kvnextpool, hashtable->poolcap * sizeof(size));
    memcpy(out.buckets, hashtable->buckets, hashtable->nbuckets * sizeof(usize));
    out.len = hashtable->len;
    return out;
}

void hashtable_forEach(const HashTable *hashtable, MISSY_CLOSURE(void, fn, const void *)) {
    for (usize i=0;i<hashtable->len;++i)
        fn(MISSY_GET_PTR_IDX(hashtable->kvpool, i, hashtable->pairsize));
}
