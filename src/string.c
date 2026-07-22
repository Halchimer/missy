#include <missy/string.h>

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool string_isView(String string) {
    return string.alloc == nullptr;
}

String string_view(const cstr c_str) {
    return (String) {nullptr, c_str, strlen(c_str)};
}

String string_fromCstr(const cstr c_str) {
    return string_fromCstr_ex(&GlobalMallocAllocator, c_str);
}

String string_fromCstr_ex(Allocator *alloc, const cstr c_str) {
    String out;
    out.alloc = alloc;
    out.len = strlen(c_str);
    out.c_str = allocator_alloc(alloc, out.len + 1);
    memcpy(out.c_str, c_str, out.len + 1);
    return out;
}

String _string_format_ex_internal(Allocator *alloc, const cstr format, va_list args) {
    va_list args_copy;
    va_copy(args_copy, args);
    int len = vsnprintf(NULL, 0, format, args_copy);
    va_end(args_copy);

    if (len < 0) {
        va_end(args);
        return NULL_STRING;
    }

    cstr str = allocator_alloc(alloc, len + 1);
    if (!str) {
        va_end(args);
        return NULL_STRING;
    }

    vsnprintf(str, len + 1, format, args);
    va_end(args);

    return (String){ .alloc=alloc, .c_str = str, .len = (usize)len };
}

String string_format(const cstr format, ...) {
    va_list args;
    va_start(args, format);
    return _string_format_ex_internal(&GlobalMallocAllocator, format, args);
}

String string_format_ex(Allocator *alloc, const cstr format, ...) {
    va_list args;
    va_start(args, format);
    return _string_format_ex_internal(alloc, format, args);
}

String string_clone(String string) {
    return string_clone_ex(string.alloc?string.alloc:(&GlobalMallocAllocator), string);
}

String string_clone_ex(Allocator *alloc, String string) {
    cstr ptr = allocator_alloc(alloc, string.len + 1);
    memcpy(ptr, string.c_str, string.len + 1);
    return (String) {alloc, ptr, string.len};
}

String string_slice(String string, usize start, usize end) {
    if (end < start) return NULL_STRING;
    if (start >= string.len) return NULL_STRING;
    if (end >= string.len) end = string.len - 1;
    return (String) {nullptr, string.c_str + start, end - start};
}

void string_free(String *string) {
    if (!string->alloc) return;
    if (!allocator_hasFree(string->alloc)) return;
    allocator_free(string->alloc, string->c_str);
}

String string_concat(String a, String b) {
    return string_concat_ex(a.alloc, a, b);
}

String string_concat_ex(Allocator *alloc, String a, String b) {
    cstr str = allocator_alloc(alloc, a.len + b.len + 1);
    if (!str) return NULL_STRING;
    memcpy(str, a.c_str, a.len);
    memcpy(str + a.len, b.c_str, b.len);
    str[a.len + b.len] = '\0';

    return (String){
        .c_str = str,
        .len = a.len + b.len
    };
}

bool string_equals(String a, String b) {
    if (a.len != b.len) return false;
    for (usize i = 0; i < a.len; ++i)
        if (a.c_str[i] != b.c_str[i]) return false;
    return true;
}

bool string_starts_with(String str, String prefix) {
    if (str.len < prefix.len) return false;
    for (usize i = 0; i < prefix.len; ++i)
        if (str.c_str[i] != prefix.c_str[i]) return false;
    return true;
}

bool string_ends_with(String str, String suffix) {
    if (str.len < suffix.len) return false;
    for (usize i = 0; i < suffix.len; ++i)
        if (str.c_str[str.len - suffix.len + i] != suffix.c_str[i]) return false;
    return true;
}

Array string_split(String str, const char delimiter) {
    Array out = array_new(1, sizeof(String));
    usize start = 0;
    for (usize i = 0; i < str.len; ++i) {
        if (str.c_str[i] != delimiter) continue;
        String s = string_slice(str, start, i);
        array_push(&out, &s);
        start = i + 1;
    }
    if (start < str.len) {
        String s = string_slice(str, start, str.len);
        array_push(&out, &s);
    }
    return out;
}

void string_uppercase(String *str) {
    for (usize i = 0; i < str->len; ++i) {
        if (str->c_str[i] >= 'a' && str->c_str[i] <= 'z')
            str->c_str[i] -= 32;
    }
}

void string_lowercase(String *str) {
    for (usize i = 0; i < str->len; ++i) {
        if (str->c_str[i] >= 'A' && str->c_str[i] <= 'Z')
            str->c_str[i] += 32;
    }
}

String string_trim(String *str) {
    usize start = 0;
    while (start < str->len && str->c_str[start] == ' ') ++start;
    usize end = str->len - 1;
    while (end >= 0 && str->c_str[end] == ' ') --end;
    return string_slice(*str, start, end + 1);
}


void string_print(String str) {
    fwrite(str.c_str, sizeof(char), str.len, stdout);
}

String string_input(String str) {
    const usize buf_size = 256;
    usize len = 0;
    usize cap = buf_size;
    char *buf = malloc_alloc(&GlobalMallocator, cap);
    if (!buf) return NULL_STRING;

    string_print(str);

    int c;
    while ((c = getchar()) != EOF && c != '\n') {
        if (len + 1 >= cap) {
            cap *= 2;
            char *tmp = malloc_realloc(&GlobalMallocator, buf, 0, cap);
            if (!tmp) {
                free(buf);
                return NULL_STRING;
            }
            buf = tmp;
        }
        buf[len++] = (char)c;
    }

    buf[len] = '\0';
    return (String){ .c_str = buf, .len = len };
}

void string_forEach(String *str, MISSY_CLOSURE(void, fn, char, usize)) {
    for (usize i = 0; i < str->len; ++i)
        fn(str->c_str[i], i);
}

int32 string_parseInt(String str) {
    return (int32)string_parseInt64(str);
}
int64 string_parseInt64(String str) {
    String str_copy = string_trim(&str);
    int64 out = 0;
    bool sign = str_copy.c_str[0] == '-';
    for (usize i = sign?1:0; i < str_copy.len; ++i) {
        char c = str_copy.c_str[i];
        if (c < '0' || c > '9') return 0;
        out = out * 10 + (c - '0');
    }
    return sign ? -out : out;
}
float32 string_parseFloat(String str) {
    return (float32)string_parseFloat64(str);
}
float64 string_parseFloat64(String str) {
    String str_copy = string_trim(&str);
    float64 out = 0;
    bool sign = str_copy.c_str[0] == '-';
    size dot = -1;
    for (usize i = sign?1:0; i < str_copy.len; ++i) {
        char c = str_copy.c_str[i];
        if (c == '.') {
            if (dot >= 0) return 0;
            dot = i;
            continue;
        } else if (c < '0' || c > '9') return 0;
        if (dot < 0)
            out = out * 10 + (c - '0');
        else
            out += (c - '0') / powf(10, i - dot);
    }
    return sign ? -out : out;
}

