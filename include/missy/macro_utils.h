#pragma once
#include <stdlib.h>

//
// enable compatibility mode by defining MISSY_COMPAT
// this will improve portability, sacrificing some features
//

//#define MISSY_COMPAT

#define MISSY_CONCAT_INNER(A, B) A ## B
#define MISSY_CONCAT(A, B) MISSY_CONCAT_INNER(A, B)

#ifndef __has_extension
#define __has_extension(x) 0
#endif

#ifndef HAS_CLEANUP
#if defined(__clang__)
  #if __has_attribute(cleanup)
    #define HAS_CLEANUP 1
  #else
    #define HAS_CLEANUP 0
  #endif
#elif defined(__GNUC__)
  #if (__GNUC__ > 4) || (__GNUC__ == 4 && __GNUC_MINOR__ >= 9)  // cleanup dispo depuis GCC 4.9+ pour certains types
    #define HAS_CLEANUP 1
  #else
    #define HAS_CLEANUP 0
  #endif
#else
  #define HAS_CLEANUP 0
#endif
#endif

#ifndef HAS_FP16
#if defined(__clang__)
  #if __has_extension(c_fp16)
    #define HAS_FP16 1
  #else
    #define HAS_FP16 0
  #endif
#elif defined(__GNUC__)
  #if (__GNUC__ > 7) || (__GNUC__ == 7 && __GNUC_MINOR__ >= 0)
    #define HAS_FP16 1
  #else
    #define HAS_FP16 0
  #endif
#else
  #define HAS_FP16 0
#endif
#endif

#if __has_extension(blocks) && !defined(MISSY_COMPAT)
  #warning "MISSY : Blocks enabled."
  #define MISSY_CLOSURE(Ret, Name, ...) Ret (^Name)(__VA_ARGS__)
#else
  #warning "MISSY : Blocks disabled."
  #define MISSY_CLOSURE(Ret, Name, ...) Ret (*Name)(__VA_ARGS__)
#endif

#define MISSY_GET_PTR_IDX(Ptr, Idx, ItSize) ((byte *)Ptr + (Idx) * (ItSize))

#define cloneptr(ptr, size) ({void *out = malloc(size); memcpy(out, ptr, size); out;})

// Smart memomry allocation
#if HAS_CLEANUP && !defined(MISSY_COMPAT)

#define destructor(Fn) __attribute__((cleanup(Fn)))
static inline void missy_smart_free(void *ptr) {free(*(void **) ptr);}
#define smart __attribute__((cleanup(missy_smart_free)))

#else

#define destructor(Fn)
#define smart

#endif

#define MISSY_MIN(A, B) ((A) < (B) ? (A) : (B))
#define MISSY_MAX(A, B) ((A) > (B) ? (A) : (B))

// KVPair Utils

#define Struct_KvPair(K, V) struct {K key; V value;}