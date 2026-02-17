#include "str.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


// -- Strings (RAW) ---
char *str_raw_trim(char *s) {
    if (s == NULL) return NULL;

    char *start = s;
    while (isspace((unsigned char)*start)) start++;

    if (*start == '\0') {
        *s = '\0';
        return s;
    }

    // use 'dst' to shift the trimmed sing to the start of 's',
    // preserving 's' as the original base pointer.
    char *dst = s;
    if (start != s) {
        while ((*dst++ = *start++));
    }

    char *end;
    end = s;
    while (*end) end++;
    end--;

    while (end >= s && isspace((unsigned char)*end)) *end-- = '\0';

    return s;
}

int str_raw_strcasecmp(const char *s1, const char *s2) {
    unsigned char c1, c2;
    while (*s1 || *s2) {
        c1 = (unsigned char)*s1;
        c2 = (unsigned char)*s2;
        c1 = (unsigned char)tolower(c1);
        c2 = (unsigned char)tolower(c2);
        if (c1 != c2) return c1 - c2;
        if (*s1) s1++;
        if (*s2) s2++;
    }
    return 0;
}

char *str_raw_normpath(char *path) {
    if (path == NULL) return NULL;

    char *p = path;
    while (*p) {
        if (*p == '\\') *p = '/';
        p++;
    }

    return path;
}

char *str_raw_strdup(const char *s) {
    if (!s) return NULL;

    size_t n_s = strlen(s);
    char *buf = malloc(n_s + 1);
    if (!buf) return NULL;

    memcpy(buf, s, n_s + 1);
    return buf;
}

// -- Strings (Dynamic) ---
static bool str_grow(Str *s, size_t min_capacity) {
    if (!str_is_valid(s)) return false;

    if (min_capacity == 0 || min_capacity > STR_MAX_CAP) return false;

    if (s->capacity >= min_capacity) return true;

    size_t new_cap = s->capacity ? s->capacity : STR_INIT_CAP;
    while (new_cap < min_capacity) {
        if (new_cap > STR_MAX_CAP / 2) {
            new_cap = STR_MAX_CAP;
            break;
        }
        new_cap *= 2;
    }

    char *new_data = realloc(s->data, new_cap);
    if (!new_data) return false;

    s->data = new_data;
    s->capacity = new_cap;

    return true;
}

str_error_t str_init(Str *s) {
    if (!s) return STR_ERR_NULL_PTR_ARG;

    if (s->data != NULL || s->capacity != 0 || s->length != 0)
        return STR_ERR_DOUBLE_INIT;

    s->data = malloc(STR_INIT_CAP);
    if (!s->data) return STR_ERR_ALLOC_FAIL;

    s->data[0] = '\0';
    s->length = 0;
    s->capacity = STR_INIT_CAP;

    return STR_OK;
}

str_error_t str_init_fmt(Str *s, const char *fmt, ...) {
    if (!s || !fmt) return STR_ERR_NULL_PTR_ARG;

    if (s->data != NULL || s->capacity != 0 || s->length != 0)
        return STR_ERR_DOUBLE_INIT;

    // calculate needed string length (excluding '\0')
    va_list args;
    va_start(args, fmt);
    int needed = vsnprintf(NULL, 0, fmt, args);
    va_end(args);

    if (needed < 0) return STR_ERR_FMT;

    size_t capacity = (size_t)needed + 1;

    if (capacity > STR_MAX_CAP) return STR_ERR_OVERFLOW;

    s->data = malloc(capacity);
    if (!s->data) return STR_ERR_ALLOC_FAIL;

    s->capacity = capacity;

    va_start(args, fmt);
    vsnprintf(s->data, s->capacity, fmt, args);
    va_end(args);

    s->length = (size_t)needed;

    return STR_OK;
}

void str_free(Str *s) {
    if (!s) return;
    free(s->data);
    s->data = NULL;
    s->length = 0;
    s->capacity = 0;
}

str_error_t str_reserve(Str *s, size_t needed_cap) {
    if (!str_is_valid(s)) return STR_ERR_INVALID_INPUT_STR;
    if (needed_cap == 0 || needed_cap > STR_MAX_CAP)
        return STR_ERR_INVALID_CAP;
    if (!str_grow(s, needed_cap)) return STR_ERR_GROW;
    return STR_OK;
}

str_error_t str_set(Str *s, const char *src) {
    if (!str_is_valid(s)) return STR_ERR_INVALID_INPUT_STR;
    if (!src) return STR_ERR_NULL_PTR_ARG;

    size_t n = strlen(src);

    if (!str_grow(s, n + 1)) return STR_ERR_GROW;

    memcpy(s->data, src, n + 1);
    s->length = n;

    return STR_OK;
}

str_error_t str_copy(Str *s, const Str *src) {
    if (!str_is_valid(s) || !str_is_valid(src))
        return STR_ERR_INVALID_INPUT_STR;

    if (!str_grow(s, src->length + 1)) return STR_ERR_GROW;

    memcpy(s->data, src->data, src->length + 1);
    s->length = src->length;

    return STR_OK;
}

str_error_t str_append_str(Str *s, const Str *other) {
    if (!str_is_valid(s) || !str_is_valid(other))
        return STR_ERR_INVALID_INPUT_STR;

    if (!str_grow(s, s->length + other->length + 1)) return STR_ERR_GROW;

    memcpy(s->data + s->length, other->data, other->length + 1);
    s->length += other->length;

    return STR_OK;
}

str_error_t str_append_cstr(Str *s, const char *cstr) {
    if (!str_is_valid(s)) return STR_ERR_INVALID_INPUT_STR;
    if (!cstr) return STR_ERR_NULL_PTR_ARG;

    size_t slen = strlen(cstr);

    if (!str_grow(s, s->length + slen + 1)) return STR_ERR_GROW;

    memcpy(s->data + s->length, cstr, slen + 1);
    s->length += slen;

    return STR_OK;
}

str_error_t str_append_char(Str *s, char c) {
    if (!str_is_valid(s)) return STR_ERR_INVALID_INPUT_STR;

    if (!str_grow(s, s->length + 2)) return STR_ERR_GROW;
    s->data[s->length++] = c;
    s->data[s->length] = '\0';

    return STR_OK;
}

bool str_is_valid(const Str *s) {
    if (!s || !s->data) return false;
    if (s->capacity == 0 || s->length > s->capacity) return false;
    if (s->capacity > STR_MAX_CAP) return false;
    if (s->data[s->length] != '\0') return false;
    return true;
}
