#include <missy/random.h>

#include <time.h>

uint32 pcg_hash32(uint32 x) {
    uint32 state = x * 747796405u + 2891336453u;
    uint32 word = (state >> ((state >> 28u) + 4u)) * 277803737u;
    return (word >> 22u) ^ word;
}
uint64 pcg_hash64(uint64 x) {
    uint64_t state = x * 6364136223846793005ULL + 1442695040888963407ULL;
    uint64_t word  = (state >> ((state >> 60u) + 4u)) * 15750249268501108917ULL;
    return (word >> 32u) ^ word;
}

Random random_newFromSeed(usize seed) {
    return (Random) { pcg_hash64(seed) };
}

Random random_new() {
    return (Random) { pcg_hash64(time(nullptr)) };
}

float32 random_float(Random *random) {
    float32 out = ((float32)pcg_hash32(random->state)) / UINT32_MAX;
    random->state = pcg_hash64(random->state + 1);
    return out;
}

float64 random_float64(Random *random) {
    float32 out = ((float64)pcg_hash64(random->state)) / UINT64_MAX;
    random->state = pcg_hash64(random->state + 1);
    return out;
}

float32 random_floatRange(Random *random, float32 min, float32 max) {
    return min + (max - min) * random_float(random);
}

float64 random_float64Range(Random *random, float64 min, float64 max) {
    return min + (max - min) * random_float64(random);
}

float32 random_floatRangeDistribute(Random *random, float32 min, float32 max, MISSY_CLOSURE(float32, fn, float32)) {
    return min + (max - min) * fn(random_float(random));
}
float64 random_float64RangeDistribute(Random *random, float64 min, float64 max, MISSY_CLOSURE(float64, fn, float64)) {
    return min + (max - min) * fn(random_float64(random));
}