#include "json_lexer.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

static char peek(const JsonLexer *l) { return *l->pos; }
static char advance(JsonLexer *l) {
    char c = *l->pos++;
    if (c == '\n') { l->line++; l->column = 1; }
    else l->column++;
    return c;
}
static void fail(JsonLexer *l, const char *message) {
    if (!l->error[0]) 
        snprintf(l->error, sizeof l->error , 
            "%s at line %zu, column %zu", 
            message, l->line, l->column
        );
}
static int is_digit(char c) { return c >= '0' && c <= '9'; }
static int is_hex(char c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}
static JsonToken token(JsonTokenType type, const char *start, size_t len, size_t line, size_t column) {
    JsonToken t = { type, start, len, line, column }; return t;
}

void json_lexer_init(JsonLexer *lexer, const char *src) {
    lexer->src = src; lexer->pos = src; lexer->line = 1; lexer->column = 1; lexer->error[0] = '\0';
}

JsonToken json_lexer_next(JsonLexer *lexer) {
    while (peek(lexer) == ' ' || 
        peek(lexer) == '\t' || 
        peek(lexer) == '\r' || 
        peek(lexer) == '\n') advance(lexer);

    const char *start = lexer->pos; size_t line = lexer->line, column =lexer->column;
    char c = peek(lexer);
    if (!c) return token(TOKEN_EOF, start, 0, line, column);
    advance(lexer);
    switch (c) {
        case '{': return token(TOKEN_LBRACE, start, 1, line, column);
        case '}': return token(TOKEN_RBRACE, start, 1, line, column);
        case '[': return token(TOKEN_LBRACKET, start, 1, line, column);
        case ']': return token(TOKEN_RBRACKET, start, 1, line, column);
        case ':': return token(TOKEN_COLON, start, 1, line, column);
        case ',': return token(TOKEN_COMMA, start, 1, line, column);
        case '"': 
            while (peek(lexer) && peek(lexer) != '"') {
                unsigned char ch = (unsigned char)peek(lexer);
                if (ch < 0x20) {
                    fail(lexer, "Unescaped control character in string");
                    return token(TOKEN_INVALID, start, (size_t)(lexer->pos - start), line, column);
                }
                if (ch == '\\') {
                    advance(lexer);
                    char e = peek(lexer);
                    if (!e) {
                        fail(lexer, "Unterminated escape sequence");
                        return token(TOKEN_INVALID, start, (size_t)(lexer->pos - start), line, column);
                    }
                    if (e == 'u') {
                        advance(lexer);
                        for (size_t i = 0; i < 4; i++) {
                            if (!is_hex(peek(lexer))) {
                                fail(lexer, "Invalid Unicode escape");
                                return token(TOKEN_INVALID, start, (size_t)(lexer->pos - start), line, column);
                            }
                            advance(lexer);
                        }
                    } else if (e == '"' || e == '\\' || e == '/' || e == 'b' || e == 'n' || e == 'r' || e == 't' || e == 'f') {
                        advance(lexer);
                    } else {
                        fail(lexer, "Invalid string escape");
                        return token(TOKEN_INVALID, start, (size_t)(lexer->pos - start), line, column);
                    }
                } else {
                    advance(lexer);
                }
            }
            if (peek(lexer) != '"') {
                fail(lexer, "Unterminated string");
                return token(TOKEN_INVALID, start, (size_t)(lexer->pos - start), line, column);
            }
            advance(lexer);
            return token(TOKEN_STRING, start, (size_t)(lexer->pos - start), line, column);

        default: break;
    }
    if (c == '-' || is_digit(c)) {
        if (c == '-') {
            if (!is_digit(peek(lexer))) {
                fail(lexer, "Leading zero in number");
                return token(TOKEN_INVALID, start, (size_t)(lexer->pos - start), line, column);
            }
            c = advance(lexer);
        }
        if (c == '0') {
            if (is_digit(peek(lexer))) {
                fail(lexer, "Leading zero in number");
                return token(TOKEN_INVALID, start, (size_t)(lexer->pos - start), line, column);
            }
        } else {
            while (is_digit(peek(lexer))) advance(lexer);
        }
        if (peek(lexer) == '.') {
            advance(lexer);
            if (!is_digit(peek(lexer))) {
                fail(lexer, "Expected digit after decimal point");
                return token(TOKEN_INVALID, start, (size_t)(lexer->pos - start), line, column);
            }
            while (is_digit(peek(lexer))) advance(lexer);
        }
        if (peek(lexer) == 'e' || peek(lexer) == 'E') {
            advance(lexer);
            if (peek(lexer) == '-' || peek(lexer) == '+') advance(lexer);
            if (!is_digit(peek(lexer))) {
                fail(lexer, "Expected exponent digits");
                return token(TOKEN_INVALID, start, (size_t)(lexer->pos - start), line, column);
            }
            while (is_digit(peek(lexer))) advance(lexer);
        }
        return token(TOKEN_NUMBER, start, (size_t)(lexer->pos - start), line, column);
    }

    const char *word = start;
    size_t n = 1;
    while ((start[n] >= 'a' && start[n] <= 'z') || (start[n] >= 'A' && start[n] <= 'Z')) n++;

    for (size_t i = 1; i < n; i++) advance(lexer);

    if (n == 4 && memcmp(word, "true", 4) == 0)  return token(TOKEN_TRUE,  start, 4, line, column);
    if (n == 5 && memcmp(word, "false", 5) == 0) return token(TOKEN_FALSE, start, 5, line, column);
    if (n == 4 && memcmp(word, "null", 4) == 0)  return token(TOKEN_NULL,  start, 4, line, column);

    while ((*lexer->pos >= 'a' && *lexer->pos <= 'z') || (*lexer->pos >= 'A' && *lexer->pos <= 'Z')) advance(lexer);
    fail(lexer, "Unexpected character or keyword");
    return token(TOKEN_INVALID, start, (size_t)(lexer->pos - start), line, column);
}