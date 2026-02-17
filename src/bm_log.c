#include "bm_log.h"

#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

typedef struct {
    const char* color;
    const char* label;
} bm_log_level_info_t;

#define X(name, color) [BM_##name] = {color, #name},
static const bm_log_level_info_t bm_log_level_table[] = {BM_LOG_LEVEL_LIST};
#undef X

#define BM_LOG_LEVEL_COUNT                                                     \
    (sizeof(bm_log_level_table) / sizeof(bm_log_level_table[0]))

static inline bool bm_log_level_is_valid(bm_log_level_t level) {
    return (size_t)level < BM_LOG_LEVEL_COUNT;
}

static inline void bm_log_prefix(char* buf, size_t bufsize,
                                 bm_log_level_t level, FILE* out) {
    assert(buf && bufsize > 0);

    const char* color = bm_log_level_table[level].color;
    const char* label = bm_log_level_table[level].label;

    if (!out || !isatty(fileno(out))) {
        color = "";
    }

    snprintf(buf, bufsize, "[%s%s\033[0m]: ", color, label);
}

static void bm_log_vprint(FILE* out, const char* prefix, const char* fmt,
                          va_list args) {
    assert(fmt && *fmt);

    if (!out) out = stdout;

    assert(prefix != NULL && *prefix);

    fputs(prefix, out);
    vfprintf(out, fmt, args);
    fputc('\n', out);

    if (out == stdout || out == stderr) fflush(out);
}

void bm_log(bm_log_level_t level, const char* fmt, ...) {
    if (!fmt || !*fmt) return;

    if (!bm_log_level_is_valid(level)) {
        level = BM_LOG_DEFAULT;
    }

    char prefix[64];
    bm_log_prefix(prefix, sizeof(prefix), level, stderr);

    va_list args;
    va_start(args, fmt);
    bm_log_vprint(stderr, prefix, fmt, args);
    va_end(args);
}
