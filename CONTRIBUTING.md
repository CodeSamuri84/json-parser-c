# Contributing

1. Create a focused branch for your change.
2. Keep the public API in `include/json.h` and implementation details in `src/`.
3. Add regression tests for bug fixes and tests for new behavior.
4. Keep examples short and runnable.
5. Run `cmake --preset debug`, `cmake --build --preset debug`, and `ctest --preset debug`.
6. Submit a pull request describing the change and its compatibility impact.

Use C99 and keep compiler warnings enabled. Public API changes should be documented in both `doc/API.md` and `doc/API.fa.md`.
