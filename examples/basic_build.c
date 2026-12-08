#include "json.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    JsonValue *root = json_new_object();
    char *text;
    if (!root) return EXIT_FAILURE;

    JsonValue *name = json_new_string("Ava");
    if (!name || json_object_set(root, "name", name) < 0) {
        json_value_free(name);
        json_value_free(root);
        return EXIT_FAILURE;
    }
    JsonValue *age = json_new_number_integer(28);
    if (!age || json_object_set(root, "age", age) < 0) {
        json_value_free(age);
        json_value_free(root);
        return EXIT_FAILURE;
    }

    text = json_stringify(root, 2);
    if (!text) {
        json_value_free(root);
        return EXIT_FAILURE;
    }
    puts(text);
    free(text);
    json_value_free(root);
    return EXIT_SUCCESS;
}
