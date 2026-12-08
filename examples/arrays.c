#include "json.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    JsonValue *items = json_new_array();
    if (!items) return EXIT_FAILURE;

    for (int i = 1; i <= 3; ++i) {
        JsonValue *number = json_new_number_integer(i * 10);
        if (!number || json_array_push(items, number) != 0) {
            json_value_free(number);
            json_value_free(items);
            return EXIT_FAILURE;
        }
    }

    for (size_t i = 0; i < json_array_size(items); ++i)
        printf("items[%zu] = %lld\n", i,
               json_get_integer(json_array_get(items, i)));

    json_value_free(items);
    return EXIT_SUCCESS;
}
