#include "json.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    JsonError error;
    JsonValue *root;
    const char *path = argc > 1 ? argv[1] : "examples/sample.json";

    root = json_parse_file(path, &error);
    if (!root) {
        fprintf(stderr, "%s (line %zu, column %zu)\n",
                error.message, error.line, error.column);
        return EXIT_FAILURE;
    }

    printf("Loaded JSON document successfully.\n");
    printf("Project: %s\n", json_get_string(json_object_get(root, "project")));
    json_value_free(root);
    return EXIT_SUCCESS;
}
