#include "json.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_parse_and_unicode(void) {
    JsonError err;
    const char *src =
        "{\"name\":\"Ali\\nReza\",\"age\":25,\"ok\":true,"
        "\"items\":[-0,1.25,2e3,null,{\"x\":\"\\uD83D\\uDE00\"}]}";
    JsonValue *v = json_parse(src, &err);
    assert(v != NULL);
    assert(strcmp(json_get_string(json_object_get(v, "name")), "Ali\nReza") == 0);
    assert(json_get_integer(json_object_get(v, "age")) == 25);
    assert(json_get_bool(json_object_get(v, "ok")) == 1);
    JsonValue *items = json_object_get(v, "items");
    assert(json_array_size(items) == 5);
    assert(json_get_integer(json_array_get(items, 0)) == 0);
    assert(json_get_float(json_array_get(items, 1)) == 1.25);
    assert(json_get_float(json_array_get(items, 2)) == 2000.0);
    assert(strcmp(json_get_string(json_object_get(json_array_get(items, 4), "x")),
                  "\xF0\x9F\x98\x80") == 0);
    json_value_free(v);
}

static void test_roundtrip_and_output(void) {
    JsonError err;
    JsonValue *v = json_parse("{\"a\":[1,true,\"x\"],\"f\":1.0}", &err);
    assert(v != NULL);
    char *compact = json_stringify(v, 0);
    assert(compact != NULL);
    assert(strstr(compact, "\"f\":1.0") != NULL);
    JsonValue *again = json_parse(compact, &err);
    assert(again != NULL);
    assert(json_array_size(json_object_get(again, "a")) == 3);
    free(compact);

    char *pretty = json_stringify(v, 2);
    assert(pretty && strchr(pretty, '\n'));
    assert(strstr(pretty, "\n  \"a\": [") != NULL);
    free(pretty);

    FILE *f = tmpfile();
    assert(f != NULL);
    assert(json_dump(f, v, 2) == 0);
    rewind(f);
    char buffer[1024];
    size_t n = fread(buffer, 1, sizeof(buffer) - 1, f);
    buffer[n] = '\0';
    assert(strstr(buffer, "\"a\"") != NULL);
    fclose(f);
    json_value_free(again);
    json_value_free(v);
}

static void test_invalid_documents(void) {
    JsonError err;
    const char *bad[] = {
        "{\"x\":01}", "[1,]", "{\"x\":}", "true false", "\"bad\\q\"",
        "-", "1.", "[", "{\"x\":1,}", "\"unterminated",
        "\"\\uD800\"", "\"\\uDC00\"", "NaN", "/*comment*/ 1", NULL
    };
    for (size_t i = 0; bad[i]; ++i) {
        JsonValue *v = json_parse(bad[i], &err);
        assert(v == NULL);
        assert(err.message[0] != '\0');
    }
}

static void test_container_api(void) {
    JsonValue *obj = json_new_object();
    JsonValue *arr = json_new_array();
    assert(obj && arr);
    assert(json_object_set(obj, "x", json_new_number_integer(4)) == 0);
    assert(json_object_set(obj, "x", json_new_number_integer(9)) == 1);
    assert(json_get_integer(json_object_get(obj, "x")) == 9);
    assert(json_object_set(obj, "bad", NULL) == -1);
    assert(json_array_push(arr, json_new_string("first")) == 0);
    assert(json_array_push(arr, json_new_null()) == 0);
    assert(json_array_size(arr) == 2);
    assert(strcmp(json_get_string(json_array_get(arr, 0)), "first") == 0);
    assert(json_array_get(arr, 99) == NULL);
    assert(json_object_get(obj, "missing") == NULL);
    JsonValue *integer = json_new_number_integer(2);
    assert(integer && json_get_float(integer) == 2.0);
    json_value_free(integer);
    json_value_free(arr);
    json_value_free(obj);
}


static void test_parse_file(void) {
    const char *path = "json_parser_test_input.json";
    FILE *file = fopen(path, "wb");
    assert(file != NULL);
    assert(fputs("{\"from_file\":true}", file) >= 0);
    assert(fclose(file) == 0);

    JsonError err;
    JsonValue *root = json_parse_file(path, &err);
    assert(root != NULL);
    assert(json_get_bool(json_object_get(root, "from_file")) == 1);
    json_value_free(root);
    assert(remove(path) == 0);
}

static void test_nesting_limit(void) {
    JsonError err;
    const size_t depth = 520;
    char *input = (char *)malloc(depth * 2 + 2);
    assert(input != NULL);
    for (size_t i = 0; i < depth; ++i) input[i] = '[';
    input[depth] = '0';
    for (size_t i = 0; i < depth; ++i) input[depth + 1 + i] = ']';
    input[depth * 2 + 1] = '\0';
    assert(json_parse(input, &err) == NULL);
    assert(strstr(err.message, "nesting depth") != NULL);
    free(input);
}

static void test_errors_and_null_arguments(void) {
    JsonError err;
    assert(json_parse(NULL, &err) == NULL);
    assert(strcmp(err.message, "Input is NULL") == 0);
    assert(json_parse("?", NULL) == NULL);
    assert(json_parse_file(NULL, &err) == NULL);
    assert(json_parse_file("this-file-should-not-exist.json", &err) == NULL);
    assert(json_stringify(NULL, 0) == NULL);
    assert(json_dump(NULL, NULL, 0) == -1);
    assert(json_new_string(NULL) == NULL);
}

int main(void) {
    test_parse_and_unicode();
    test_roundtrip_and_output();
    test_invalid_documents();
    test_container_api();
    test_parse_file();
    test_nesting_limit();
    test_errors_and_null_arguments();
    puts("All json-parser-c tests passed.");
    return 0;
}
