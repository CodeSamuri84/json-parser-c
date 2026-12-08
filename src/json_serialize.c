#include "json.h"
#include "json_internal.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define JSON_SERIALIZE_MAX_DEPTH 512u

typedef struct JsonWriter {
    FILE *stream;
    char *data;
    size_t length;
    size_t capacity;
    int failed;
    unsigned int indent;
} JsonWriter;

static int writer_write(JsonWriter *w, const char *s, size_t n) {
    if (w->failed) return -1;
    if (w->stream) {
        if (n && fwrite(s, 1, n, w->stream) != n) {
            w->failed = 1;
            return -1;
        }
        return 0;
    }

    if (n > SIZE_MAX - w->length - 1) {
        w->failed = 1;
        return -1;
    }
    size_t needed = w->length + n + 1;
    if (needed > w->capacity) {
        size_t cap = w->capacity ? w->capacity : 128;
        while (cap < needed) {
            if (cap > SIZE_MAX / 2) { cap = needed; break; }
            cap *= 2;
        }
        char *p = realloc(w->data, cap);
        if (!p) { w->failed = 1; return -1; }
        w->data = p;
        w->capacity = cap;
    }
    memcpy(w->data + w->length, s, n);
    w->length += n;
    w->data[w->length] = '\0';
    return 0;
}

static int writer_cstr(JsonWriter *w, const char *s) {
    return writer_write(w, s, strlen(s));
}

static int writer_char(JsonWriter *w, char c) {
    return writer_write(w, &c, 1);
}

static int writer_indent(JsonWriter *w, size_t depth) {
    if (!w->indent) return 0;
    if (writer_char(w, '\n') != 0) return -1;
    for (size_t i = 0; i < depth; ++i) {
        for (unsigned int j = 0; j < w->indent; ++j) {
            if (writer_char(w, ' ') != 0) return -1;
        }
    }
    return 0;
}

static int write_string(JsonWriter *w, const char *s) {
    static const char hex[] = "0123456789abcdef";
    if (!s || writer_char(w, '"') != 0) return -1;

    for (const unsigned char *p = (const unsigned char *)s; *p; ++p) {
        unsigned char c = *p;
        switch (c) {
            case '"': if (writer_cstr(w, "\\\"") != 0) return -1; break;
            case '\\': if (writer_cstr(w, "\\\\") != 0) return -1; break;
            case '\b': if (writer_cstr(w, "\\b") != 0) return -1; break;
            case '\f': if (writer_cstr(w, "\\f") != 0) return -1; break;
            case '\n': if (writer_cstr(w, "\\n") != 0) return -1; break;
            case '\r': if (writer_cstr(w, "\\r") != 0) return -1; break;
            case '\t': if (writer_cstr(w, "\\t") != 0) return -1; break;
            default:
                if (c < 0x20) {
                    char escape[6] = {'\\', 'u', '0', '0', hex[c >> 4], hex[c & 0x0f]};
                    if (writer_write(w, escape, sizeof escape) != 0) return -1;
                } else if (writer_char(w, (char)c) != 0) return -1;
        }
    }
    return writer_char(w, '"');
}

static int write_value(JsonWriter *w, const JsonValue *v, size_t depth) {
    if (!v || depth > JSON_SERIALIZE_MAX_DEPTH) return -1;

    char number[64];
    int n;
    switch (v->type) {
        case JSON_NULL:
            return writer_cstr(w, "null");
        case JSON_BOOLEAN:
            return writer_cstr(w, v->u.boolean ? "true" : "false");
        case JSON_NUMBER_INTEGER:
            n = snprintf(number, sizeof number, "%lld", v->u.number_integer);
            return (n < 0 || (size_t)n >= sizeof number) ? -1 : writer_write(w, number, (size_t)n);
        case JSON_NUMBER_UNSIGNED:
            n = snprintf(number, sizeof number, "%llu", v->u.number_unsigned);
            return (n < 0 || (size_t)n >= sizeof number) ? -1 : writer_write(w, number, (size_t)n);
        case JSON_NUMBER_FLOAT: {
            if (!isfinite(v->u.number_float)) return -1;
            n = snprintf(number, sizeof number, "%.17g", v->u.number_float);
            if (n < 0 || (size_t)n >= sizeof number) return -1;
            if (writer_write(w, number, (size_t)n) != 0) return -1;
            /* Keep floating-point values distinguishable from integer values
             * when the shortest representation has no decimal/exponent. */
            if (!strchr(number, '.') && !strchr(number, 'e') && !strchr(number, 'E'))
                return writer_cstr(w, ".0");
            return 0;
        }
        case JSON_STRING:
            return write_string(w, v->u.string);
        case JSON_ARRAY: {
            if (writer_char(w, '[') != 0) return -1;
            for (size_t i = 0; i < v->u.array.count; ++i) {
                if (i && writer_char(w, ',') != 0) return -1;
                if (w->indent && writer_indent(w, depth + 1) != 0) return -1;
                if (write_value(w, v->u.array.items[i], depth + 1) != 0) return -1;
            }
            if (v->u.array.count && w->indent && writer_indent(w, depth) != 0) return -1;
            return writer_char(w, ']');
        }
        case JSON_OBJECT: {
            if (writer_char(w, '{') != 0) return -1;
            size_t i = 0;
            for (JsonHashMap *m = v->u.object.head; m; m = m->next, ++i) {
                if (i && writer_char(w, ',') != 0) return -1;
                if (w->indent && writer_indent(w, depth + 1) != 0) return -1;
                if (write_string(w, m->key) != 0 || writer_char(w, ':') != 0) return -1;
                if (w->indent && writer_char(w, ' ') != 0) return -1;
                if (write_value(w, m->value, depth + 1) != 0) return -1;
            }
            if (i && w->indent && writer_indent(w, depth) != 0) return -1;
            return writer_char(w, '}');
        }
        default:
            return -1;
    }
}

char *json_stringify(const JsonValue *value, unsigned int indent) {
    JsonWriter w = {0};
    w.indent = indent;
    if (write_value(&w, value, 0) != 0 || w.failed) {
        free(w.data);
        return NULL;
    }
    if (!w.data) {
        w.data = malloc(1);
        if (!w.data) return NULL;
        w.data[0] = '\0';
    }
    return w.data;
}

int json_dump(FILE *stream, const JsonValue *value, unsigned int indent) {
    if (!stream || !value) return -1;
    JsonWriter w = {0};
    w.stream = stream;
    w.indent = indent;
    if (write_value(&w, value, 0) != 0 || w.failed) return -1;
    return ferror(stream) ? -1 : 0;
}