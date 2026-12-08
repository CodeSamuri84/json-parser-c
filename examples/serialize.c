#include "json.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    JsonError error;
    JsonValue *value = json_parse("{\"message\":\"hello\\nworld\",\"ok\":true}", &error);
    if (!value) {
        fprintf(stderr, "Parse error: %s\n", error.message);
        return EXIT_FAILURE;
    }

    /* indent=0 produces compact JSON; indent=4 pretty-prints. */
    puts("Compact:");
    json_dump(stdout, value, 0);
    puts("\nPretty:");
    json_dump(stdout, value, 4);
    putchar('\n');

    json_value_free(value);
    return EXIT_SUCCESS;
}
