#pragma once

#include "macro_utils.h"
#include "types.h"

uint32 pcg_hash32(uint32 x);
uint64 pcg_hash64(uint64 x);

typedef struct Random {
    usize state;
} Random;

Random random_newFromSeed(usize seed);
Random random_new();

float32 random_float(Random *random);
float64 random_float64(Random *random);

float32 random_floatRange(Random *random, float32 min, float32 max);
float64 random_float64Range(Random *random, float64 min, float64 max);

float32 random_floatRangeDistribute(Random *random, float32 min, float32 max, MISSY_CLOSURE(float32, fn, float32));
float64 random_float64RangeDistribute(Random *random, float64 min, float64 max, MISSY_CLOSURE(float64, fn, float64));
