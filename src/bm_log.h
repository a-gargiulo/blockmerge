#ifndef BM_LOG_H
#define BM_LOG_H

#define BM_LOG_LEVEL_LIST                                                      \
    X(DEBUG, "\033[92m")                                                       \
    X(INFO, "\033[94m")                                                        \
    X(WARNING,"\033[93m")                                                      \
    X(ERROR, "\033[91m")

typedef enum {
#define X(name, color) BM_##name,
    BM_LOG_LEVEL_LIST 
#undef X
    BM_LOG_DEFAULT = BM_DEBUG
} bm_log_level_t;

void bm_log(bm_log_level_t level, const char *fmt, ...);

#endif  // BM_LOG_H 
