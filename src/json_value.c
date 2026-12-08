#include "json.h"
#include "json_internal.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static char *duplicate_string(const char *s) {
    size_t n;
    char *copy;
    if (!s) return NULL;
    n = strlen(s);
    if (n == SIZE_MAX) return NULL;
    copy = (char *)malloc(n + 1);
    if (!copy) return NULL;
    memcpy(copy, s, n + 1);
    return copy;
}

static JsonValue *allocate_value(JsonType type) {
    JsonValue *v = (JsonValue *)calloc(1, sizeof(*v));
    if (v) v->type = type;
    return v;
}

JsonValue *json_new_null(void) { return allocate_value(JSON_NULL); }

JsonValue *json_new_bool(int b) {
    JsonValue *v = allocate_value(JSON_BOOLEAN);
    if (v) v->u.boolean = b ? 1 : 0;
    return v;
}

JsonValue *json_new_number_integer(long long n) {
    JsonValue *v = allocate_value(JSON_NUMBER_INTEGER);
    if (v) v->u.number_integer = n;
    return v;
}

JsonValue *json_new_number_unsigned(size_t n) {
    JsonValue *v = allocate_value(JSON_NUMBER_UNSIGNED);
    if (v) v->u.number_unsigned = n;
    return v;
}

JsonValue *json_new_number_float(double n) {
    JsonValue *v = allocate_value(JSON_NUMBER_FLOAT);
    if (v) v->u.number_float = n;
    return v;
}

JsonValue *json_new_string(const char *s) {
    JsonValue *v;
    char *copy;
    if (!s) return NULL;
    copy = duplicate_string(s);
    if (!copy) return NULL;
    v = allocate_value(JSON_STRING);
    if (!v) { free(copy); return NULL; }
    v->u.string = copy;
    return v;
}

JsonValue *json_new_array(void) { return allocate_value(JSON_ARRAY); }
JsonValue *json_new_object(void) { return allocate_value(JSON_OBJECT); }

int json_array_push(JsonValue *arr, JsonValue *item) {
    JsonValue **items;
    size_t capacity;
    if (!arr || arr->type != JSON_ARRAY || !item) return -1;
    if (arr->u.array.count == arr->u.array.capacity) {
        if (arr->u.array.capacity > SIZE_MAX / 2) return -1;
        capacity = arr->u.array.capacity ? arr->u.array.capacity * 2 : 4;
        if (capacity > SIZE_MAX / sizeof(*items)) return -1;
        items = (JsonValue **)realloc(arr->u.array.items, capacity * sizeof(*items));
        if (!items) return -1;
        arr->u.array.items = items;
        arr->u.array.capacity = capacity;
    }
    arr->u.array.items[arr->u.array.count++] = item;
    return 0;
}

int json_object_set(JsonValue *obj, const char *key, JsonValue *val) {
    JsonHashMap *m;
    char *key_copy;
    if (!obj || obj->type != JSON_OBJECT || !key || !val) return -1;
    for (m = obj->u.object.head; m; m = m->next) {
        if (strcmp(m->key, key) == 0) {
            if (m->value == val) return 1;
            json_value_free(m->value);
            m->value = val;
            return 1;
        }
    }
    key_copy = duplicate_string(key);
    if (!key_copy) return -1;
    m = (JsonHashMap *)malloc(sizeof(*m));
    if (!m) { free(key_copy); return -1; }
    m->key = key_copy;
    m->value = val;
    m->next = NULL;
    if (obj->u.object.tail) obj->u.object.tail->next = m;
    else obj->u.object.head = m;
    obj->u.object.tail = m;
    obj->u.object.count++;
    return 0;
}

int json_get_bool(const JsonValue *v) {
    return v && v->type == JSON_BOOLEAN ? v->u.boolean : 0;
}
long long json_get_integer(const JsonValue *v) {
    return v && v->type == JSON_NUMBER_INTEGER ? v->u.number_integer : 0;
}
size_t json_get_unsigned(const JsonValue *v) {
    return v && v->type == JSON_NUMBER_UNSIGNED ? v->u.number_unsigned : 0;
}
double json_get_float(const JsonValue *v) {
    if (!v) return 0.0;
    if (v->type == JSON_NUMBER_FLOAT) return v->u.number_float;
    if (v->type == JSON_NUMBER_INTEGER) return (double)v->u.number_integer;
    if (v->type == JSON_NUMBER_UNSIGNED) return (double)v->u.number_unsigned;
    return 0.0;
}
const char *json_get_string(const JsonValue *v) {
    return v && v->type == JSON_STRING ? v->u.string : NULL;
}
size_t json_array_size(const JsonValue *arr) {
    return arr && arr->type == JSON_ARRAY ? arr->u.array.count : 0;
}
JsonValue *json_array_get(const JsonValue *arr, size_t i) {
    if (!arr || arr->type != JSON_ARRAY || i >= arr->u.array.count) return NULL;
    return arr->u.array.items[i];
}
JsonValue *json_object_get(const JsonValue *obj, const char *key) {
    JsonHashMap *m;
    if (!obj || obj->type != JSON_OBJECT || !key) return NULL;
    for (m = obj->u.object.head; m; m = m->next)
        if (strcmp(m->key, key) == 0) return m->value;
    return NULL;
}
const char *json_value_type_name(const JsonType t) {
    switch (t) {
        case JSON_NULL: return "null";
        case JSON_BOOLEAN: return "boolean";
        case JSON_STRING: return "string";
        case JSON_ARRAY: return "array";
        case JSON_OBJECT: return "object";
        case JSON_NUMBER_INTEGER:
        case JSON_NUMBER_UNSIGNED:
        case JSON_NUMBER_FLOAT: return "number";
        default: return "invalid";
    }
}
void json_value_free(JsonValue *v) {
    if (!v) return;
    if (v->type == JSON_STRING) free(v->u.string);
    else if (v->type == JSON_ARRAY) {
        size_t i;
        for (i = 0; i < v->u.array.count; ++i) json_value_free(v->u.array.items[i]);
        free(v->u.array.items);
    } else if (v->type == JSON_OBJECT) {
        JsonHashMap *m = v->u.object.head;
        while (m) {
            JsonHashMap *next = m->next;
            free(m->key);
            json_value_free(m->value);
            free(m);
            m = next;
        }
    }
    free(v);
}
