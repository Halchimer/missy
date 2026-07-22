#include "random.h"

#include <missy/array.h>

TEST(RandomTests) {

    SECTION("Random number generators update their state after a number is generated") {

        Random random = random_newFromSeed(0);

        usize oldState = random.state;
        random_float(&random);
        ASSERT(random.state != oldState);

    }

    SECTION("Random ranges output numbers in the provided range.") {

        Random random = random_new();

        float32 min = 57.0f, max = 12.0f;
        for (usize i = 0; i < 1000; i++) {
            float32 x = random_floatRange(&random, 12.0f, 57.0f);
            min = MISSY_MIN(min, x);
            max = MISSY_MAX(max, x);
        }
        ASSERT(min >= 12.0f);
        ASSERT(max <= 57.0f);

    }
}