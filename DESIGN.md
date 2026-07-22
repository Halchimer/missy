# Design principles of Missy

## Naming Conventions

In Missy, data structures are named in PascalCase and variables in snake case.

Functions are named in camelCase, and functions associated with a struct, like the push function of an array, start with
the associated type's name in lowercase followed by '_' as a suffix.

Some functions also have the '_ex' suffix, indicating they are extended versions of another function, with additional parameters
such as, and usually, an allocator.

## Memory Allocation

Memory allocation with missy is abstracted through the use of allocators.
Types of allocators include, as an exemple, Mallocator, MonotonicAllocator, ArenaAllocator etc...

Those allocators implement a virtual table, therefore allowing their use through a generic Allocator struct.
You can convert any allocator with a function like allocator_fromMyAllocator(MyAllocator *alloc).

## Collections & Memory allocating data structures

Collections allocate their memory through the use of allocators. They store a pointer to their allocator.
you can create a new instance of any Collection / Struct with a new and/or new_ex function, taking parameters specific
to the said data structure as well as, for the extended version, an allocator.

Collections are guaranteed to implement iterators, and some rudimentary functions such as new, destroy, clone and forEach,
some of them having an extended variant (new_ex and clone_ex).

By default, unless specified otherwise or inherent to the struct's definition, all collectionsare guaranteed to store their
resources contiguously in memory.

