#pragma once

#include "array.h"
#include "types.h"
#include "memory.h"

typedef char *cstr;

typedef struct String {
    Allocator *alloc;
    cstr c_str;
    usize len;
} String;
constexpr String NULL_STRING = (String) {nullptr, nullptr, 0};

#define SmartString String destructor(string_free)

bool string_isView(String string);

String string_view(const cstr c_str);

String string_fromCstr(const cstr c_str);
String string_fromCstr_ex(Allocator* alloc, const cstr c_str);

String string_format(const cstr format, ...) __attribute__((format(printf, 1, 2)));
String string_format_ex(Allocator *alloc, const cstr format, ...) __attribute__((format(printf, 2, 3)));

String string_clone(String string);
String string_clone_ex(Allocator *alloc, String string);

String string_slice(String string, usize start, usize end);
void string_free(String *string);

String string_concat(String a, String b);
String string_concat_ex(Allocator *alloc, String a, String b);

bool string_equals(String a, String b);
bool string_starts_with(String str, String prefix);
bool string_ends_with(String str, String suffix);

Array string_split(String str, const char delimiter);

void string_uppercase(String *str);
void string_lowercase(String *str);
String string_trim(String *str);

void string_print(String str);

String string_input(String str);

int32 string_parseInt(String str);
int64 string_parseInt64(String str);
float32 string_parseFloat(String str);
float64 string_parseFloat64(String str);

void string_forEach(String *str, MISSY_CLOSURE(void, fn, char, usize));