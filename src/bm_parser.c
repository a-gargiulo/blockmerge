#include "bm_parser.h"

#include <assert.h>
#include <ctype.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>


static bool get_file_size(const char* file_name, uint64_t* file_size) {
    assert(file_name && file_size);
    struct stat st;
    if(stat(file_name, &st) != 0) return false;
    *file_size = (uint64_t)st.st_size;
    return true;
}

bool bm_parser_init(BmParser *parser, const char *file_name) {
    assert(parser && file_name);

    int fd = open(file_name, O_RDONLY);
    if (fd < 0) {
        BM_PARSER_SET_ERROR(
            parser, BM_PARSER_ERR_OPEN, "Could not open %s", file_name);
        return false;
    }
    
    if (!get_file_size(file_name, &parser->file_size)) {
        BM_PARSER_SET_ERROR(
            parser, BM_PARSER_ERR_STAT, "Could not get file size");
        close(fd);
        return false;
    }

    if (parser->file_size == 0) {
        BM_PARSER_SET_ERROR(
            parser, BM_PARSER_ERR_EMPTY_FILE,
            "File %s is empty", file_name);
        close(fd);
        return false;
    }

    parser->buf = (const unsigned char *)mmap(
        NULL, (size_t)parser->file_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);

    if (parser->buf == MAP_FAILED) {
        BM_PARSER_SET_ERROR(
            parser, BM_PARSER_ERR_MMAP, "Could not map %s", file_name);
        return false;
    } 

    parser->file_name = strdup(file_name);
    if (!parser->file_name) {
        BM_PARSER_SET_ERROR(
            parser, BM_PARSER_ERR_ALLOC,
            "Could not allocate memory for file name");
        if (munmap((void *)parser->buf, parser->file_size) != 0) {
            fprintf(stderr, 
                    "[WARNING]: failed to unmap buffer after failing"
                    "to allocate memory for file name. Potential memory "
                    "leak.\n");
        }

        parser->buf = NULL;
        return false;
    }

    parser->offset = 0;
    parser->line_number = 0;
    parser->tok_start = NULL;
    parser->tok_len = 0;
    parser->status = BM_PARSER_OK;
    parser->err_msg[0] = '\0'; 

    return true;
}


bool bm_parser_destroy(BmParser *parser) {
    assert(parser);

    bool success = true;

    if (parser->buf) {
        if (munmap((void *)parser->buf, (size_t)parser->file_size) != 0) { 
            BM_PARSER_SET_ERROR(
                parser, BM_PARSER_ERR_MUNMAP,
                "Could not unmap %s", parser->file_name);
            success = false;
        }
        parser->buf = NULL;
    }

    free((void *)parser->file_name);
    parser->file_name = NULL;

    parser->file_size = 0;
    parser->offset = 0;
    parser->line_number = 0;
    parser->tok_start = NULL;
    parser->tok_len = 0;

    if (success) {
        parser->status = BM_PARSER_OK;
        parser->err_msg[0] = '\0';
    }

    return success;
}

bool bm_parser_is_eof(const BmParser *parser) {
    assert(parser);
    return parser->offset >= parser->file_size;
}

uint64_t bm_parser_remaining_bytes(const BmParser *parser) {

    assert(parser);
    if (bm_parser_is_eof(parser)) return 0; 
    return parser->file_size - parser->offset;
}

int bm_parser_peek_byte(const BmParser *parser) {
    assert(parser);
    if (bm_parser_is_eof(parser)) return -1;
    return parser->buf[parser->offset];
}

int bm_parser_next_byte(BmParser *parser) {
    assert(parser);

    int byte = bm_parser_peek_byte(parser);
    if (byte == -1) return -1;
    if (byte == '\n') parser->line_number++;

    parser->offset++;
    return byte;
}


bool bm_parser_advance(BmParser *parser, uint64_t increment) {
    assert(parser);

    if (increment > bm_parser_remaining_bytes(parser)) return false;

    const unsigned char *p = parser->buf + parser->offset;
    const unsigned char *end = p + increment;
    while ((p = memchr(p, '\n', end - p)) != NULL) {
        parser->line_number++;
        p++;
    }

    parser->offset += increment;
    return true;
}

void bm_parser_rewind(BmParser *parser) {
    assert(parser);
    parser->offset = 0;
    parser->line_number = 0;
    return;
}

uint64_t bm_parser_tell(const BmParser *parser) {
    assert(parser);
    return parser->offset;
}


bool bm_parser_seek(BmParser *parser, uint64_t offset) {
    assert(parser);

    if (offset >= parser->file_size) return false;

    const unsigned char *p = parser->buf;
    const unsigned char *end = parser->buf + offset;
    uint64_t line_number = 0;
    while ((p = memchr(p, '\n', end - p)) != NULL) {
        line_number++;
        p++;
    }

    parser->line_number = line_number;
    parser->offset = offset;
    return true;
}


bool bm_parser_skip_whitespace(BmParser *parser) {
    assert(parser);

    const unsigned char *start  = parser->buf + parser->offset;
    const unsigned char *p = start;
    const unsigned char *end = parser->buf + parser->file_size;

    while(p < end && isspace(*p)) {
        p++;
    }

    parser->offset = (uint64_t)(p - parser->buf);

    const unsigned char *q = start;
    while ((q = memchr(q, '\n',  p - q)) != NULL) {
        parser->line_number++;
        q++;
    }

    return p != start;
}


bool bm_parser_skip_comment(BmParser *parser) {
    assert(parser);

    int byte = bm_parser_peek_byte(parser); 
    if (byte != '#') return false;

    const unsigned char *p = parser->buf + parser->offset;
    const unsigned char *end = parser->buf + parser->file_size;

    while(p < end && *p != '\n') p++;
    
    parser->offset = (uint64_t)(p - parser->buf);

    if (p < end) {
        parser->offset++;
        parser->line_number++;
    }

    return true;
}

bool bm_parser_skip_line(BmParser *parser) {
    assert(parser);

    if (bm_parser_is_eof(parser)) return false;
    
    const unsigned char *p = parser->buf + parser->offset;
    const unsigned char *end = parser->buf + parser->file_size;

    while(p < end && *p != '\n') {
        p++;
    }
    
    parser->offset = (uint64_t)(p - parser->buf);

    if (p < end) {
        parser->offset++;
        parser->line_number++;
    }

    return true;
}

bool bm_parser_next_token(BmParser *parser) {
    assert(parser);

    if (bm_parser_is_eof(parser)) return false;

    const unsigned char *p     = parser->buf + parser->offset;
    const unsigned char *end   = parser->buf + parser->file_size;
    uint64_t line_count        = 0;

    while (p < end) {
        if (*p == '#') {
            while (p < end && *p != '\n') p++;
            if (p < end) { p++; line_count++; }
        } else if (isspace(*p)) {
            if (*p == '\n') line_count++;
            p++;
        } else {
            break;
        }
    }

    if (p >= end) {
        parser->offset = parser->file_size;
        parser->line_number += line_count;
        return false;
    }

    const unsigned char *start = p;

    while (p < end && !isspace(*p) && *p != '#') p++;

    parser->tok_start = start;
    parser->tok_len = (size_t)(p - start);
    parser->offset = (uint64_t)(p - parser->buf);
    parser->line_number += line_count;

    return true;
}


bool bm_parser_peek_token(const BmParser *parser, const unsigned char **tok_start, size_t *tok_len) {
    assert(parser && tok_start && tok_len > 0);

    if (bm_parser_is_eof(parser)) return false;

    const unsigned char *p = parser->buf + parser->offset;
    const unsigned char *end = parser->buf + parser->file_size;

    while (p < end) {
        if (*p == '#') {
            while (p < end && *p != '\n') p++;
            if (p < end) p++;
        } else if (isspace(*p)) {
            p++;
        } else {
            break;
        }
    }

    if (p >= end) return false;

    const unsigned char *start = p;

    while (p < end && !isspace(*p) && *p != '#') {
        p++;
    }

    *tok_start = start;
    *tok_len = (size_t)(p - start);

    return true;

}


bool bm_parser_expect_token(BmParser *parser, const char *lit)
{
    assert(parser && lit);

    if (!bm_parser_next_token(parser))
        return false;

    size_t lit_len = strlen(lit);

    if (parser->tok_len != lit_len)
        return false;

    return memcmp(parser->tok_start, lit, lit_len) == 0;
}

bool bm_token_equals(const BmParser *parser, const char *lit)
{
    size_t lit_len = strlen(lit);

    if (parser->tok_len != lit_len)
        return false;

    return memcmp(parser->tok_start, lit, lit_len) == 0;
}

