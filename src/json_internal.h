#ifndef JSON_INTERNAL_H
#define JSON_INTERNAL_H

#include "json.h"

#include <stddef.h>

typedef struct JsonHashMap {
    char *key;
    JsonValue *value;
    struct JsonHashMap *next;
} JsonHashMap;

struct JsonValue {
    JsonType type;
    union {
        long long number_integer;
        unsigned long long number_unsigned;
        double number_float;
        char *string;
        int boolean;

        struct {
            struct JsonValue **items;
            size_t count;
            size_t capacity;
        } array;

        struct {
            JsonHashMap *head;
            JsonHashMap *tail;
            size_t count;
        } object;
    } u;
};

#endif
