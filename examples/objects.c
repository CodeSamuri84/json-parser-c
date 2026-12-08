#include "json.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    JsonValue *person = json_new_object();
    const char *read_name;
    if (!person) return EXIT_FAILURE;

    JsonValue *name = json_new_string("Sam");
    if (!name || json_object_set(person, "name", name) < 0) {
        json_value_free(name);
        json_value_free(person);
        return EXIT_FAILURE;
    }
    JsonValue *active = json_new_bool(1);
    if (!active || json_object_set(person, "active", active) < 0) {
        json_value_free(active);
        json_value_free(person);
        return EXIT_FAILURE;
    }

    read_name = json_get_string(json_object_get(person, "name"));
    printf("name: %s\n", read_name ? read_name : "(missing)");
    printf("active: %s\n",
           json_get_bool(json_object_get(person, "active")) ? "yes" : "no");
    json_value_free(person);
    return EXIT_SUCCESS;
}
