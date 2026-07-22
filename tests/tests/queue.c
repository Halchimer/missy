#include "queue.h"

TEST(QueueTests) {

    Queue queue = queue_new(16, int);

    SECTION("Queue Initialisation") {
        REQUIRE(queue.alloc != nullptr);
        REQUIRE(queue.data != nullptr);

        ASSERT(queue.len == 0);
        ASSERT(queue.capacity == 16);
        ASSERT(queue.item_size == sizeof(int));
        ASSERT(queue.item_align == alignof(int));
    }

    SECTION("Adding Items") {
        int x = 12;
        queue_enqueue(&queue, &x);

        ASSERT(queue.len == 1);

        int y = 16;
        queue_enqueue(&queue, &y);

        ASSERT(queue.len == 2);

        int *z = queue_peek(&queue);

        ASSERT(*z == 12);
    }

    SECTION("Dequeueing") {
        int *px = queue_dequeue(&queue);
        REQUIRE(px != nullptr);
        int x = *px;
        ASSERT(x == 12);
        ASSERT(queue.len == 1);

        int *py = queue_dequeue(&queue);
        REQUIRE(py != nullptr);
        int y = *py;
        ASSERT(y == 16);
        ASSERT(queue.len == 0);

        int *a = queue_peek(&queue);
        ASSERT(a == nullptr);

        int *z = queue_dequeue(&queue);
        ASSERT(z == nullptr, "Dequeueing an empty queue should return a null pointer.");
    }

    SECTION("Reallocating") {
        for (int i = 0; i<16; ++i) {
            int x = 10;
            queue_enqueue(&queue, &x);
        }

        ASSERT(queue.len == queue.capacity);

        int y = 20;
        queue_enqueue(&queue, &y);
        ASSERT(queue.len == 17);
        ASSERT(queue.capacity == 32);

        int z = *(int*)queue_peek(&queue);

        ASSERT(z == 10, "Checking if reallocation corrupts queue's data.");
    }

}