#include "json.h"
#include "json_internal.h"
#include "json_lexer.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <limits.h>

#define JSON_PARSE_MAX_DEPTH 512u

typedef struct Parser {
    JsonLexer lexer;
    JsonToken current;
    JsonError *error;
    size_t depth;
} Parser;

static void set_error(Parser *p, size_t line, size_t column, const char *message) {
    if (!p->error || p->error->message[0]) return;
    p->error->line = line; p->error->column = column;
    snprintf(p->error->message, sizeof p->error->message , "%s", message);
}

static void next(Parser *p) {
    p->current = json_lexer_next(&p->lexer);
    if (p->current.type == TOKEN_INVALID && p->error && !p->error->message[0]) {
        p->error->line = p->current.line; p->error->column = p->current.column;
        snprintf(p->error->message, sizeof(p->error->message), "%s", p->lexer.error[0] ? p->lexer.error : "invalid token");
    }
}
static int hex4(const char *s, unsigned *out) {
    unsigned v = 0;
    for (size_t i = 0; i < 4; i++) {
        char c = s[i];
        unsigned d;
        if (c >= '0' && c <= '9') d = (unsigned)(c - '0');
        else if (c >= 'a' && c <= 'f') d = (unsigned)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') d = (unsigned)(c - 'A' + 10);
        else return 0;
        v = (v << 4) | d;
    }
    *out = v;
    return 1;
}

static size_t utf8_write(char *out, unsigned cp) {
    if (cp <= 0x7f) { out[0] = (char)cp; return 1; }
    if (cp <= 0x7ff) {
        out[0] = (char)(0xc0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3f));
        return 2;
    }
    if (cp <= 0xffff) {                       /* ← اصلاح: 0x7ffff → 0xffff */
        out[0] = (char)(0xe0 | (cp >> 12));
        out[1] = (char)(0x80 | ((cp >> 6) & 0x3f));
        out[2] = (char)(0x80 | (cp & 0x3f));
        return 3;
    }
    out[0] = (char)(0xf0 | (cp >> 18));
    out[1] = (char)(0x80 | ((cp >> 12) & 0x3f));
    out[2] = (char)(0x80 | ((cp >> 6) & 0x3f));
    out[3] = (char)(0x80 | (cp & 0x3f));
    return 4;
}

static char *decode_string(Parser *p, JsonToken t) {
    size_t max = t.length ? t.length : 1;
    char *out = malloc(max + 1);
    if (!out) { set_error(p, t.line, t.column, "out of memory"); return NULL; }
    size_t n = 0;
    for (size_t i = 1; i + 1 < t.length; i++) {
        unsigned char c = (unsigned char)t.start[i];
        if (c != '\\') { out[n++] = (char)c; continue; }
        char e = t.start[++i];
        switch (e) {
            case '"':  out[n++] = '"'; break;
            case '\\': out[n++] = '\\'; break;
            case '/':  out[n++] = '/'; break;
            case 'b':  out[n++] = '\b'; break;
            case 'f':  out[n++] = '\f'; break;
            case 'n':  out[n++] = '\n'; break;
            case 'r':  out[n++] = '\r'; break;
            case 't':  out[n++] = '\t'; break;
            case 'u': {
                unsigned cp = 0;
                if (i + 4 >= t.length - 1 || !hex4(t.start + i + 1, &cp)) {
                    free(out); 
                    set_error(p,t.line,t.column,"Invalid Unicode escape"); 
                    return NULL;
                }

                i += 4;
                if (cp >= 0xd800 && cp <= 0xdbff) {
                    if (i + 6 >= t.length - 1 || t.start[i + 1] != '\\' || t.start[i + 2] != 'u') { 
                        free(out); 
                        set_error(p,t.line,t.column,"Missing low surrogate"); 
                        return NULL; 
                    }
                    unsigned low=0; 
                    if(!hex4(t.start + i + 3 ,&low) || low < 0xdc00 || low > 0xdfff) { 
                        free(out); 
                        set_error(p,t.line,t.column,"Invalid low surrogate"); 
                        return NULL; 
                    }
                    cp = 0x10000 + ((cp-0xd800) << 10) + (low - 0xdc00); 
                    i += 6;
                } else if (cp >= 0xdc00 && cp <= 0xdfff) { 
                    free(out); 
                    set_error(p,t.line,t.column,"Unexpected low surrogate");  
                    return NULL; 
                }
                n += utf8_write(out + n,cp); 
                break;
            }
            default:
                free(out); 
                set_error(p,t.line,t.column,"Invalid string escape"); 
                return NULL;
        }
    }
    out[n]='\0'; 
    return out;
}

static JsonValue *parse_value(Parser *p);

static JsonValue *parse_string(Parser *p) {
    JsonToken t = p->current; 
    
    char *s = decode_string(p, t); 
    if(!s) return NULL;
    
    JsonValue *v = json_new_string(s); 
    free(s); 
    if (!v) {                                   /* ← اضافه شد */
        set_error(p, t.line, t.column, "out of memory");
        return NULL;
    }
    next(p); 
    
    return v;
}

static JsonValue *parse_number(Parser *p) {
    JsonToken t = p->current;
    char *buf = malloc(t.length+1); 
    if(!buf) {
        set_error(p,t.line,t.column,"out of memory");
        return NULL;
    }
    memcpy(buf,t.start,t.length); 
    buf[t.length] = '\0';

    JsonValue *v = NULL; 
    errno=0;

    if (strchr(buf,'.') || strchr(buf,'e') || strchr(buf,'E')) {
        char *end = NULL; 
        double d = strtod(buf,&end);
        if (errno == ERANGE || !end || *end || !isfinite(d)) 
            set_error(p,t.line,t.column,"Number is outside supported range");
        else v = json_new_number_float(d);
    } else if (buf[0] == '-') {
        char *end = NULL; 
        long long n = strtoll(buf,&end,10);
        if(errno == ERANGE || !end || *end) 
            set_error(p,t.line,t.column,"Integer is outside supported range");
        else v = json_new_number_integer(n);
    } else {
        char *end = NULL; 
        unsigned long long n = strtoull(buf,&end,10);
        if (errno == ERANGE || !end || *end || n > (unsigned long long)SIZE_MAX) 
            set_error(p,t.line,t.column,"Unsigned integer is outside supported range");
        else if(n <= (unsigned long long)LLONG_MAX) v = json_new_number_integer((long long)n);
        else v = json_new_number_unsigned((size_t)n);
    }
    free(buf);
    if (!v && (!p->error || !p->error->message[0]))
        set_error(p, t.line, t.column, "out of memory");
    if (v) next(p);
    return v;
}

static JsonValue *parse_array(Parser *p) {
    JsonValue *arr = json_new_array(); 
    if (!arr) {                                 /* ← اضافه شد */
        set_error(p, p->current.line, p->current.column, "out of memory");
        return NULL;
    }
    next(p);
    if(p->current.type == TOKEN_RBRACKET){ 
        next(p);
        return arr;
    }
    for (;;) {
        JsonValue *item = parse_value(p);
        if(!item) {
            json_value_free(arr);
            return NULL;
        }
        if(json_array_push(arr,item) != 0){
            json_value_free(item);
            json_value_free(arr);
            set_error(p,p->current.line,p->current.column,"Could not append array item");
            return NULL;
        }
        if(p->current.type == TOKEN_RBRACKET) {
            next(p);
            return arr;
        }
        if(p->current.type != TOKEN_COMMA) {
            set_error(p,p->current.line,p->current.column,"Expected ',' or ']' in array");
            json_value_free(arr);
            return NULL;
        }
        next(p);
    }
}

static JsonValue *parse_object(Parser *p) {
    JsonValue *obj = json_new_object(); 
    if (!obj) {                                 /* ← اضافه شد */
        set_error(p, p->current.line, p->current.column, "out of memory");
        return NULL;
    }
    next(p);
    if(p->current.type == TOKEN_RBRACE) {
        next(p);
        return obj;
    }
    for (;;) {
        if(p->current.type != TOKEN_STRING) {
            set_error(p,p->current.line,p->current.column,"Expected string key in object");
            json_value_free(obj);
            return NULL;
        }
        char *key = decode_string(p,p->current); 
        if(!key) {
            json_value_free(obj);
            return NULL;
        } 
        next(p);
        if(p->current.type != TOKEN_COLON) {
            set_error(p,p->current.line,p->current.column,"Expected ':' after object key");free(key);
            json_value_free(obj);
            return NULL;
        }
        next(p); 
        JsonValue *val = parse_value(p);

        if(!val) {
            free(key);
            json_value_free(obj);
            return NULL;
        }
        int rc = json_object_set(obj,key,val); free(key);
        if(rc < 0) {
            json_value_free(val);
            json_value_free(obj);
            set_error(p,p->current.line,p->current.column,"Could not insert object member");
            return NULL;
        }
        if(p->current.type == TOKEN_RBRACE) {
            next(p);
            return obj;
        }
        if(p->current.type != TOKEN_COMMA) {
            set_error(p,p->current.line,p->current.column,"Expected ',' or '}' in object");
            json_value_free(obj);
            return NULL;
        }
        next(p);
    }
}

static JsonValue *parse_value(Parser *p) {
    JsonValue *value = NULL;
    JsonToken t = p->current;
    if (p->depth >= JSON_PARSE_MAX_DEPTH) {
        set_error(p, t.line, t.column, "Maximum JSON nesting depth exceeded");
        return NULL;
    }
    p->depth++;
    switch (p->current.type) {
        case TOKEN_LBRACE:   value = parse_object(p); break;
        case TOKEN_LBRACKET: value = parse_array(p); break;
        case TOKEN_STRING:   value = parse_string(p); break;
        case TOKEN_NUMBER:   value = parse_number(p); break;
        case TOKEN_TRUE:
            next(p);
            value = json_new_bool(1);
            if (!value) set_error(p, t.line, t.column, "out of memory");
            break;
        case TOKEN_FALSE:
            next(p);
            value = json_new_bool(0);
            if (!value) set_error(p, t.line, t.column, "out of memory");
            break;
        case TOKEN_NULL:
            next(p);
            value = json_new_null();
            if (!value) set_error(p, t.line, t.column, "out of memory");
            break;
        default:
            set_error(p, p->current.line, p->current.column, "Expected a JSON value");
            break;
    }
    p->depth--;
    return value;
}

JsonValue *json_parse(const char *text, JsonError *error) {
    if(error) {
        error->line=0;
        error->column=0;
        error->message[0]='\0';
    }
    if(!text) {
        if(error)
            snprintf(error->message,sizeof error->message,"Input is NULL");
        return NULL;
    }
    Parser p; 
    memset(&p,0,sizeof p); 
    p.error=error; 
    
    json_lexer_init(&p.lexer,text); 
    next(&p);
    
    JsonValue *root = parse_value(&p);
    if(!root) return NULL;
    if(p.current.type != TOKEN_EOF) {
        set_error(&p,p.current.line,p.current.column,"Unexpected data after JSON value");
        json_value_free(root);
        return NULL;
    }
    return root;
}

JsonValue *json_parse_file(const char *filename, JsonError *error) {
    if(error) {
        error->line = 0;
        error->column = 0;
        error->message[0] = '\0';
    }
    
    if(!filename) {
        if(error)
            snprintf(error->message,sizeof error->message,"Filename is NULL");
        return NULL;
    }
    
    FILE *f = fopen(filename,"rb"); 
    if(!f){
        if(error)
            snprintf(error->message,sizeof error->message,"Could not open file");
        return NULL;
    }
    
    if(fseek(f,0,SEEK_END) != 0) {
        fclose(f);
        if(error)
            snprintf(error->message,sizeof error->message,"Could not seek file");
        return NULL;
    }
    
    long size = ftell(f); 
    if(size < 0 || fseek(f,0,SEEK_SET) != 0) {
        fclose(f);
        if(error)
            snprintf(error->message,sizeof error->message,"Could not determine file size");
        return NULL;
    }
    
    if ((unsigned long long)size > (unsigned long long)SIZE_MAX - 1ULL) {
        fclose(f);
        if(error) snprintf(error->message, sizeof error->message, "File is too large");
        return NULL;
    }

    char *buf = malloc((size_t)size + 1);
    if(!buf) {
        fclose(f);
        if(error)
            snprintf(error->message,sizeof error->message,"Out of memory");
        return NULL;
    }
    
    size_t got = fread(buf,1,(size_t)size,f); 
    int failed = ferror(f); 
    fclose(f);
    
    if(failed || got != (size_t)size) {
        free(buf);
        if(error)
            snprintf(error->message,sizeof error->message,"Could not read file");
        return NULL;
    }
    
    buf[got] = '\0'; 
    JsonValue *v = json_parse(buf,error); 
    free(buf); 
    
    return v;
}
