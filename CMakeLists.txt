cmake_minimum_required(VERSION 4.1)
project(missy C)

set(CMAKE_C_STANDARD 23)

add_library(missy STATIC
        src/string.c
        include/missy/string.h
        src/memory.c
        include/missy/memory.h
        include/missy/macro_utils.h
        include/missy/types.h
        src/random.c
        include/missy/random.h
        src/array.c
        include/missy/array.h
        src/iterator.c
        include/missy/iterator.h
        src/HashTable.c
        include/missy/hashtable.h
        src/queue.c
        include/missy/queue.h
        src/slice.c
        include/missy/slice.h
)
target_include_directories(missy PRIVATE include)

add_executable(tests
        tests/main.c
        tests/tests/queue.c
        tests/tests/random.c
        tests/tests/random.h
        tests/tests/array.c
        tests/tests/array.h
)
target_link_libraries(tests PRIVATE missy)
target_include_directories(tests PRIVATE include)

target_compile_options(tests PRIVATE -fblocks)
target_link_libraries(tests PRIVATE BlocksRuntime)
target_link_options(tests PRIVATE -mconsole)

add_executable(sandbox
        sandbox/main.c
)
target_link_libraries(sandbox PRIVATE missy)
target_include_directories(sandbox PRIVATE include)

target_compile_options(sandbox PRIVATE -fblocks)
target_link_libraries(sandbox PRIVATE BlocksRuntime)
target_link_options(sandbox PRIVATE -mconsole)

target_compile_options(missy PRIVATE -fblocks)
target_link_libraries(missy PRIVATE BlocksRuntime)
target_link_options(missy PRIVATE -mconsole)
