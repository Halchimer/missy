
#include "picotest.h"
#include "tests/queue.h"
#include "tests/array.h"
#include "tests/random.h"

int main(void) {
    TESTS_START
    RUN_TEST(RandomTests)
    RUN_TEST(ArrayTests)
    RUN_TEST(QueueTests)
    TESTS_END
}