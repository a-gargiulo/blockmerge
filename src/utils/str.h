#ifndef STR_H
#define STR_H

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#define STR_INIT_CAP 16
#define STR_MAX_CAP (1UL << 30)


// =============================================================================
// Str object
// -----------------------------------------------------------------------------
typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} Str;

typedef enum {
    STR_OK = 0,
    STR_ERR_ALLOC_FAIL,
    STR_ERR_DOUBLE_INIT,
    STR_ERR_FMT,
    STR_ERR_GROW,
    STR_ERR_INVALID_CAP,
    STR_ERR_INVALID_INPUT_STR,
    STR_ERR_NULL_PTR_ARG,
    STR_ERR_OVERFLOW
} str_error_t;


// =============================================================================
// Internal debug macro 
// -----------------------------------------------------------------------------
#define STR_ASSERT_VALID(s)                                                    \
    do {                                                                       \
        assert((s) != NULL);                                                   \
        assert((s)->capacity > 0);                                             \
        assert((s)->capacity <= STR_MAX_CAP);                                  \
        assert((s)->length < (s)->capacity);                                   \
        assert((s)->data != NULL);                                             \
        assert((s)->data[(s)->length] == '\0');                                \
    } while (0)


// =============================================================================
// RAW string utilities 
// -----------------------------------------------------------------------------
char  *str_raw_normpath(char *path);
char  *str_raw_trim(char *s);
char  *str_raw_strdup(const char *s);
int    str_raw_strcasecmp(const char *s1, const char *s2);


// =============================================================================
// DYNAMIC string utilities 
// -----------------------------------------------------------------------------
bool          str_is_valid(const Str *s);
str_error_t   str_append_char(Str *s, char c);
str_error_t   str_append_cstr(Str *s, const char *cstr);
str_error_t   str_append_str(Str *s, const Str *other);
str_error_t   str_copy(Str *s, const Str *src);
str_error_t   str_init(Str *s);
str_error_t   str_init_fmt(Str *s, const char *fmt, ...);
str_error_t   str_reserve(Str *s, size_t needed_cap);
str_error_t   str_set(Str *s, const char *src);
void          str_free(Str *s);


#endif  // STR_H
