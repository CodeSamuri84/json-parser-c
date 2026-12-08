# API reference

Public declarations are in `include/json.h`. Include it with `#include "json.h"`.

## Data model

`JsonValue` is an opaque, heap-allocated value. Its type is one of:

- `JSON_NULL`
- `JSON_BOOLEAN`
- `JSON_NUMBER_INTEGER`
- `JSON_NUMBER_UNSIGNED`
- `JSON_NUMBER_FLOAT`
- `JSON_STRING`
- `JSON_ARRAY`
- `JSON_OBJECT`

Use `json_value_type_name()` to obtain a readable type name.

## Constructors

All constructors return a pointer or `NULL` if allocation fails. `json_new_string(NULL)` also returns `NULL`.

| Function | Description |
|---|---|
| `json_new_null()` | Create JSON null |
| `json_new_bool(int)` | Create boolean |
| `json_new_number_integer(long long)` | Create signed integer |
| `json_new_number_unsigned(size_t)` | Create unsigned integer |
| `json_new_number_float(double)` | Create floating-point number |
| `json_new_string(const char *)` | Create a string (the input is copied) |
| `json_new_array()` | Create an empty array |
| `json_new_object()` | Create an empty object |

The floating-point constructor accepts a `double`; JSON serialization fails for non-finite values (NaN and infinities), because they are not valid JSON numbers.

## Containers

### Arrays

- `json_array_push(array, value)` appends a value and returns `0` on success or `-1` on failure.
- `json_array_size(array)` returns the number of elements; invalid inputs return `0`.
- `json_array_get(array, index)` returns a borrowed pointer or `NULL` if out of range.

### Objects

- `json_object_set(object, key, value)` inserts or replaces a member.
  - `0`: new key inserted.
  - `1`: existing key replaced.
  - `-1`: invalid input or allocation failure.
- `json_object_get(object, key)` returns a borrowed pointer or `NULL` if absent.

A successful append or set transfers ownership of the supplied value to the container. A failed operation does not transfer ownership. Replacing a member frees the previous member value. Keys and strings are copied.

Do not insert the same pointer more than once, even in the same container, and do not create ownership cycles. Parsing rejects nesting deeper than 512 levels.

## Getters

Getters are type-safe and return a default value when passed a `NULL` pointer or a value of the wrong type:

| Function | Return value |
|---|---|
| `json_get_bool(v)` | `0` or `1` |
| `json_get_integer(v)` | signed integer, otherwise `0` |
| `json_get_unsigned(v)` | unsigned integer, otherwise `0` |
| `json_get_float(v)` | floating number; signed and unsigned integers are converted to `double`; otherwise `0.0` |
| `json_get_string(v)` | borrowed string pointer, otherwise `NULL` |

`json_get_string()` and container getters return borrowed pointers. Do not free them separately; they become invalid when their owning value is freed or replaced.

## Parsing

```c
JsonError error;
JsonValue *root = json_parse("{\"enabled\":true}", &error);
if (!root) {
    fprintf(stderr, "%zu:%zu: %s\n",
            error.line, error.column, error.message);
}
```

- `json_parse(text, error)` parses a NUL-terminated string.
- `json_parse_file(filename, error)` reads and parses a file in binary mode.
- Both return the root value on success and `NULL` on failure.
- `error` may be `NULL`. When provided, it is cleared before parsing and populated with line, column, and a message when possible.
- File I/O errors are reported in `message`; line and column may remain zero.

The parser accepts standard JSON only. Comments, trailing commas, malformed numbers, invalid escapes, and trailing non-whitespace characters are rejected.

## Serialization

- `json_stringify(value, indent)` returns a newly allocated NUL-terminated string, or `NULL` on failure. The caller must release it with `free()`.
- `json_dump(stream, value, indent)` writes to a `FILE *`; returns `0` on success and `-1` on failure.
- `indent == 0` produces compact JSON. A positive value is the number of spaces per nesting level.

Strings are escaped as required by JSON. Floating-point values are emitted with sufficient precision for a `double` round trip. The serializer has a nesting-depth safety limit.

## Memory

Call `json_value_free(root)` exactly once for each independently owned root. It recursively frees child values. A value returned by `json_object_get()` or `json_array_get()` is borrowed and must not be freed independently.

## Build integration

For CMake consumers:

```cmake
add_subdirectory(path/to/json-parser-c)
target_link_libraries(your_target PRIVATE json_parser)
```

The public include directory is propagated by the `json_parser` target.
