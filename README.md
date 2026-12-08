# json-parser-c

![CI](https://github.com/CodeSamuri84/json-parser-c/actions/workflows/ci.yml/badge.svg?branch=main)

![Release](https://img.shields.io/github/v/release/CodeSamuri84/json-parser-c)

![License](https://img.shields.io/github/license/CodeSamuri84/json-parser-c)

A small, dependency-free JSON parser and serializer written in C (C99). It is designed to be embedded as a reusable library in other C projects.

[فارسی](README.fa.md)

## Features

- Parse JSON strings and files.
- Build and modify JSON objects and arrays through a simple C API.
- Serialize values to compact or pretty-printed JSON.
- Decode JSON escapes and UTF-16 surrogate pairs into UTF-8.
- Report parse errors with line and column information.
- Build as a static or shared library with CMake.
- No third-party runtime dependencies.

## Requirements

- C compiler with C99 support.
- CMake 3.16 or newer.
- `make` (optional; only needed for the Makefile shortcuts).

## Build

```sh
cmake --preset release
cmake --build --preset release
ctest --preset release
```

For a debug build:

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Or use Make:

```sh
make build
make test
```

## Use in another CMake project

Add this repository as a subdirectory:

```cmake
add_subdirectory(path/to/json-parser-c)
target_link_libraries(my_app PRIVATE json_parser)
```

Then include the public header:

```c
#include "json.h"
```

## Quick start

```c
#include "json.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    JsonError error;
    JsonValue *root = json_parse("{\"language\":\"C\",\"year\":2026}", &error);
    if (!root) {
        fprintf(stderr, "JSON error at %zu:%zu: %s\n",
                error.line, error.column, error.message);
        return 1;
    }

    printf("Language: %s\n",
           json_get_string(json_object_get(root, "language")));

    char *formatted = json_stringify(root, 2);
    if (formatted) {
        puts(formatted);
        free(formatted);
    }

    json_value_free(root);
    return 0;
}
```

Compile directly:

```sh
cc -std=c99 -Iinclude app.c src/json_value.c src/json_lexer.c \
   src/json_parser.c src/json_serialize.c -lm -o app
```

## Examples

The `examples/` directory contains short, focused programs:

| File | What it demonstrates |
|---|---|
| `basic_build.c` | Creating an object and serializing it |
| `objects.c` | Setting and reading object properties |
| `arrays.c` | Creating, appending to, and reading arrays |
| `parse_file.c` | Loading a JSON document from a file |
| `modify.c` | Replacing an object property |
| `serialize.c` | Compact and pretty output |

Run an example after building, for example:

```sh
./build/release/example_basic_build
./build/release/example_parse_file
```

## API and ownership

See [`doc/API.md`](doc/API.md) for the complete API reference and [`doc/API.fa.md`](doc/API.fa.md) for Persian documentation.

Important ownership rules:

- A successful `json_array_push(array, value)` transfers ownership of `value` to the array.
- A successful `json_object_set(object, key, value)` transfers ownership of `value` to the object.
- `json_object_set` returns `0` when inserting, `1` when replacing an existing key, and `-1` on failure.
- Replacing a key frees the old value automatically.
- `json_value_free` recursively frees a value and all values owned by its containers.
- `json_stringify` returns a heap-allocated string; release it with `free()`.

Do not insert the same `JsonValue *` into multiple containers. Do not insert one pointer more than once, even into the same container. Values form an ownership tree, not a reference-counted graph. Parsing also enforces a maximum nesting depth of 512.

## Supported JSON

The parser implements the JSON value grammar: objects, arrays, strings, numbers, booleans, and null. It rejects comments, trailing commas, invalid escapes, unescaped control characters, malformed numbers, and trailing non-whitespace data.

Numbers are stored as signed integers, `size_t` unsigned integers, or `double` floating-point values. Integers larger than the platform's `SIZE_MAX` are rejected.

## Project layout

```text
include/json.h       Public API
src/                 Parser, lexer, value model, serializer
tests/               Automated tests
examples/            Small usage examples
doc/                 English and Persian documentation
```

## License

MIT. See [LICENSE](LICENSE).
