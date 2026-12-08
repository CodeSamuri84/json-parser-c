#ifndef JSON_LEXER_H
#define JSON_LEXER_H

#include <stddef.h>

typedef enum JsonTokenType {
    TOKEN_EOF = 0,
    
    TOKEN_LBRACE,   // {
    TOKEN_RBRACE,   // }

    TOKEN_LBRACKET, // [
    TOKEN_RBRACKET, // ]

    TOKEN_COLON,    // :
    TOKEN_COMMA,    // ,

    TOKEN_STRING,   // " "
    TOKEN_NUMBER,

    TOKEN_TRUE,
    TOKEN_FALSE,
    TOKEN_NULL,

    TOKEN_INVALID
} JsonTokenType;

typedef struct JsonToken {
    JsonTokenType type;

    const char *start;
    size_t length;

    size_t line;
    size_t column;
} JsonToken;

typedef struct JsonLexer {
    const char *src;
    const char *pos;

    char error[256];

    size_t line;
    size_t column;
} JsonLexer;

void      json_lexer_init(JsonLexer *lexer, const char *src);
JsonToken json_lexer_next(JsonLexer *lexer);

#endif