#pragma once

#include <stdint.h>

#include "macro_utils.h"

typedef int8_t byte;
typedef int16_t int16;
typedef int32_t int32;
typedef int64_t int64;

typedef uint8_t ubyte;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;

#if HAS_FP16
typedef _Float16 float16;
#else
typedef float float16;
#endif
typedef float float32;
typedef double float64;

typedef ssize_t size;
typedef size_t usize;

typedef intptr_t intptr;
typedef uintptr_t uintptr;
typedef ptrdiff_t ptrdiff;