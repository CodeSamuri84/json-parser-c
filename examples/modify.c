#include "json.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    JsonValue *config = json_new_object();
    JsonValue *port = json_new_number_integer(8080);
    JsonValue *host = json_new_string("127.0.0.1");
    char *output;

    if (!config || !port || !host ||
        json_object_set(config, "port", port) < 0 ||
        json_object_set(config, "host", host) < 0) {
        json_value_free(port);
        json_value_free(host);
        json_value_free(config);
        return EXIT_FAILURE;
    }

    /* Replacing a key releases the previous value automatically. */
    if (json_object_set(config, "port", json_new_number_integer(9090)) < 0) {
        json_value_free(config);
        return EXIT_FAILURE;
    }

    output = json_stringify(config, 2);
    if (!output) {
        json_value_free(config);
        return EXIT_FAILURE;
    }
    puts(output);
    free(output);
    json_value_free(config);
    return EXIT_SUCCESS;
}
