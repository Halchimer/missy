#include "array.h"

#include <missy/random.h>

TEST(ArrayTests) {

    Array array = array_new(16, int);

    SECTION("Array Initialisation") {
        ASSERT(array.alloc != nullptr);
        ASSERT(array.data != nullptr);
        ASSERT(array.len == 0);
        ASSERT(array.capacity == 16);
        ASSERT(array.item_size == sizeof(int));
        ASSERT(array.item_align == alignof(int));
        ASSERT(array.stride >= array.item_size);
    }

    SECTION("Adding, setting, inserting and removing items") {
        int x = 12;
        array_push(&array, &x);

        REQUIRE(array.len == 1);
        ASSERT(*(int*)array_get(&array, 0) == 12, "Is item really copied into the array's memory ? (and testing get function)");

        int *y = array_pop(&array);
        ASSERT(y != nullptr, "Does popping an item return the item correctly ?");
        ASSERT(*y == 12);
        ASSERT(array.len == 0, "Checking if array's length is decremented");

        int *z = array_pop(&array);
        ASSERT(z == nullptr, "Popping an empty array should return a null pointer.");
        z = array_get(&array, 0);
        ASSERT(z == nullptr, "Getting an item at an out of bound index should return a null pointer.");

        for (int i = 0; i < 16; ++i)
            array_push(&array, &i);

        REQUIRE(array.len == 16, "Setup for testing the remove function");

        array_remove(&array, 7);

        REQUIRE(array.len == 15, "Length reduced correctly");
        ASSERT(*(int*)array_get(&array, 7) == 8, "Shifted items after removed one correctly");
        ASSERT(*(int*)array_get(&array, 8) == 9);

        int a = 7;
        array_insert(&array, 7, &a);

        REQUIRE(array.len == 16, "Length increased correctly");
        ASSERT(*(int*)array_get(&array, 7) == 7, "Inserted item at correct index");
        ASSERT(*(int*)array_get(&array, 8) == 8);
        ASSERT(*(int*)array_get(&array, 9) == 9);

        int b = 10;
        array_set(&array, 7, &b);
        ASSERT(array.len == 16, "Setting an item does not change length.");
        ASSERT(*(int*)array_get(&array, 7) == 10, "Setting an item at correct index");



    }

    SECTION("Testing swap and swapback") {
        array_swap(&array, 0, 1);
        ASSERT(*(int*)array_get(&array, 0) == 1);
        ASSERT(*(int*)array_get(&array, 1) == 0);

        array_swap(&array, 0, 17);
        ASSERT(*(int*)array_get(&array, 0) == 1, "Trying to swap with an out of bound index");
        ASSERT(*(int*)array_get(&array, 1) == 0);

        array_swapback(&array, 3);
        REQUIRE(array.len == 15, "Checking swapback");
        ASSERT(*(int*)array_get(&array, 3) == 15);

        array_swapback(&array, 17);
        ASSERT(array.len == 15, "Trying to swapback with an out of bound index");
    }

    SECTION("Cloning") {
        Array clone = array_clone(&array);
        REQUIRE(clone.len == array.len);

        for (int i = 0; i < array.len; ++i) {
            int *a = (int*)array_get(&array, i);
            int *b = (int*)array_get(&clone, i);
            ASSERT(*a == *b);
        }
    }

    SECTION("Testing concatenation") {

        Array A = array_new(16, int);
        Array B = array_new(16, int);

        for (int i = 0; i < 16; ++i) {
            array_push(&A, &i);
            int b = i + 16;
            array_push(&B, &b);
        }

        REQUIRE(A.len == 16);
        REQUIRE(B.len == 16);

        Array C = array_concat(&A, &B);
        REQUIRE(C.len == 32);
        ASSERT(*(int*)array_get(&C, 0) == 0);
        ASSERT(*(int*)array_get(&C, 16) == 16);

        array_destroy(&A);
        array_destroy(&B);
        array_destroy(&C);
    }

    SECTION("Sorting") {
        Random random = random_new();
        Array arr = array_new(16, int);
        for (int i = 0; i < 16; ++i) {
            int x = (int)random_floatRange(&random, 0, 100);
            array_push(&arr, &x);
        }
        REQUIRE(arr.len == 16);

        array_sort(&arr, ^(const void* pa, const void* pb) {
            return *(int*)pa - *(int*)pb;
        });

        for (int i = 0; i < 15; ++i) {
            ASSERT(*(int*)array_get(&arr, i) <= *(int*)array_get(&arr, i+1));
        }
        array_destroy(&arr);
    }

    SECTION("Reallocating") {
        Array arr = array_new(16, int);
        REQUIRE(arr.capacity == 16);
        for (int i = 0; i<17; ++i) {
            array_push(&arr, &i);
        }

        ASSERT(arr.capacity == 32, "Capacity doubled");
        ASSERT(*(int*)array_get(&arr, 15) == 15, "Is data conserved after realloc ?");
        int* last = array_get(&arr, 16);
        ASSERT(last != nullptr, "Is new data accessible ?");
        ASSERT(*last == 16, "Checking new data not being corrupted, or correctly copied.");

    }

    array_destroy(&array);
}