#ifndef BM_PARSER_H
#define BM_PARSER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef enum {
    BM_PARSER_OK = 0,
    BM_PARSER_ERR_OPEN,
    BM_PARSER_ERR_STAT,
    BM_PARSER_ERR_EMPTY_FILE,
    BM_PARSER_ERR_ALLOC,
    BM_PARSER_ERR_MMAP,
    BM_PARSER_ERR_MUNMAP,
} bm_parser_status_t;

typedef struct {
    const char* file_name;
    const unsigned char* buf;
    uint64_t file_size;
    uint64_t offset;
    uint64_t line_number;
    const unsigned char *tok_start;
    uint64_t tok_len;
    bm_parser_status_t status;
    char err_msg[256];
} BmParser;


/*******************************************************************************
 * Core State and Control 
 ******************************************************************************/ 
bool bm_parser_init(BmParser *parser, const char *file_name);
bool bm_parser_destroy(BmParser *parser);
// bool bm_parser_reset(Bm_Parser *parser);
bool bm_parser_is_eof(const BmParser *parser);
uint64_t bm_parser_remaining_bytes(const BmParser *parser);

/*******************************************************************************
 * Position and Navigation
 ******************************************************************************/ 
int bm_parser_peek_byte(const BmParser *parser);
int bm_parser_next_byte(BmParser *parser);
bool bm_parser_advance(BmParser *parser, uint64_t increment);
void bm_parser_rewind(BmParser *parser);
uint64_t bm_parser_tell(const BmParser *parser);
bool bm_parser_seek(BmParser *parser, uint64_t offset);


/*******************************************************************************
 * Whitespace and Comments 
 ******************************************************************************/ 
bool bm_parser_skip_whitespace(BmParser *parser);
bool bm_parser_skip_line(BmParser *parser);
bool bm_parser_skip_comment(BmParser *parser);

/*******************************************************************************
 * Token Extraction 
 ******************************************************************************/ 
bool bm_parser_next_token(BmParser *parser);
bool bm_parser_peek_token(const BmParser *parser, const unsigned char **tok_start, size_t *tok_len);
bool bm_parser_expect_token(BmParser *parser, const char* lit);
bool bm_token_equals(const BmParser *parser, const char *lit);


/*******************************************************************************
 * Keyword Handling 
 ******************************************************************************/ 
bool bm_parser_next_keyword(BmParser *parser, char **keyword);
// bm_parser_expect_keyword
// bm_parser_peek_keyword

// Numeric parsing
// bm_parser_next_int
// bm_parser_next_uint
// bm_parser_next_double
// bm_parser_next_float

// String parsing
// bm_parser_next_string
// bm_parser_next_quoted_string

// Matching/testing
// bm_parser_match_char
// bm_parser_match_string
// bm_parser_match_until






#define BM_PARSER_SET_ERROR(parser, sts, ...)                                  \
    do {                                                                       \
        (parser)->status = (sts);                                              \
        snprintf((parser)->err_msg, sizeof((parser)->err_msg),                 \
                 __VA_ARGS__);                                                 \
    } while (0)




#endif // BM_PARSER_H
