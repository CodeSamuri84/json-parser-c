#ifndef JSON_H
#define JSON_H

#include <stddef.h>
#include <stdio.h>

typedef enum JsonType {
    JSON_NULL,
    JSON_NUMBER_INTEGER,
    JSON_NUMBER_UNSIGNED,
    JSON_NUMBER_FLOAT,
    JSON_BOOLEAN,
    JSON_STRING,
    JSON_ARRAY,
    JSON_OBJECT
} JsonType;

typedef struct JsonValue JsonValue;
typedef struct JsonError {
    size_t line;
    size_t column;
    char message[256];
} JsonError;

JsonValue *json_new_null(void);
JsonValue *json_new_bool(int b);
JsonValue *json_new_number_integer(long long number);
JsonValue *json_new_number_unsigned(size_t number);
JsonValue *json_new_number_float(double number);
JsonValue *json_new_string(const char *s);
JsonValue *json_new_array(void);
JsonValue *json_new_object(void);

int json_array_push(JsonValue *arr, JsonValue *item);
/* Takes ownership of item/value only when the operation succeeds.
 * json_object_set returns 0 for insertion, 1 for replacement, -1 on error. */
int json_object_set(JsonValue *obj, const char *key, JsonValue *val);

int         json_get_bool(const JsonValue *v);
long long   json_get_integer(const JsonValue *v);
size_t      json_get_unsigned(const JsonValue *v);
double      json_get_float(const JsonValue *v);
const char *json_get_string(const JsonValue *v);
size_t      json_array_size(const JsonValue *arr);
JsonValue  *json_array_get(const JsonValue *arr, size_t index);
JsonValue  *json_object_get(const JsonValue *obj, const char *key);

const char *json_value_type_name(const JsonType t);

/* Recursively destroys a value and all values owned by its containers. */
void json_value_free(JsonValue *v);

char *json_stringify(const JsonValue *value, unsigned int indent);
int json_dump(FILE *stream, const JsonValue *value, unsigned int indent);

/* Parse a NUL-terminated JSON document. Returns NULL on failure.
 * error may be NULL. */
JsonValue *json_parse(const char *text, JsonError *error);
JsonValue *json_parse_file(const char *filename, JsonError *error);

#endif
