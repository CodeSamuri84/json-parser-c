# json-parser-c

![CI](https://github.com/CodeSamuri84/json-parser-c/actions/workflows/ci.yml/badge.svg?branch=main)

یک کتابخانهٔ کوچک، مستقل و بدون وابستگی خارجی برای **خواندن، ساخت، ویرایش و تولید JSON** با زبان C (استاندارد C99). هدف پروژه این است که بتوانید آن را به‌سادگی در پروژه‌های C دیگر استفاده کنید.

[English](README.md)

## امکانات

- تجزیهٔ JSON از رشته و فایل.
- ساخت و ویرایش شیءها و آرایه‌های JSON با API سادهٔ C.
- تبدیل مقدارها به JSON فشرده یا قالب‌بندی‌شده.
- پشتیبانی از escapeهای رشته و جفت‌های surrogate در UTF-16 و تبدیل آن‌ها به UTF-8.
- گزارش خطای تجزیه همراه با شمارهٔ خط و ستون.
- ساخت کتابخانهٔ static یا shared با CMake.
- بدون وابستگی زمان اجرای خارجی.

## پیش‌نیازها

- کامپایلر C با پشتیبانی از C99
- CMake نسخهٔ 3.16 یا جدیدتر
- ابزار `make` (اختیاری)

## ساخت و اجرای تست‌ها

```sh
cmake --preset release
cmake --build --preset release
ctest --preset release
```

برای ساخت Debug:

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

یا با Make:

```sh
make build
make test
```

## استفاده در پروژهٔ CMake دیگر

مخزن را به‌صورت subdirectory اضافه کنید:

```cmake
add_subdirectory(path/to/json-parser-c)
target_link_libraries(my_app PRIVATE json_parser)
```

سپس در فایل C خود هدر عمومی را وارد کنید:

```c
#include "json.h"
```

## شروع سریع

```c
#include "json.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    JsonError error;
    JsonValue *root = json_parse("{\"language\":\"C\",\"year\":2026}", &error);
    if (!root) {
        fprintf(stderr, "خطا در %zu:%zu: %s\n",
                error.line, error.column, error.message);
        return 1;
    }

    printf("زبان: %s\n",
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

## مثال‌های آموزشی

پوشهٔ `examples/` چند برنامهٔ کوچک و مستقل دارد:

| فایل | موضوع |
|---|---|
| `basic_build.c` | ساخت object و تبدیل آن به JSON |
| `objects.c` | افزودن و خواندن propertyهای object |
| `arrays.c` | ساخت آرایه، افزودن عضو و خواندن آن |
| `parse_file.c` | خواندن JSON از فایل |
| `modify.c` | جایگزین کردن مقدار یک کلید |
| `serialize.c` | خروجی فشرده و قالب‌بندی‌شده |

برای نمونه پس از build اجرا کنید:

```sh
./build/release/example_basic_build
./build/release/example_parse_file
```

## API و مدیریت حافظه

مرجع کامل API انگلیسی در [`doc/API.md`](doc/API.md) و نسخهٔ فارسی در [`doc/API.fa.md`](doc/API.fa.md) قرار دارد.

قواعد مهم مالکیت حافظه:

- اگر `json_array_push(array, value)` موفق شود، مالکیت `value` به آرایه منتقل می‌شود.
- اگر `json_object_set(object, key, value)` موفق شود، مالکیت `value` به object منتقل می‌شود.
- خروجی `json_object_set` در درج جدید `0`، در جایگزینی کلید `1` و در خطا `-1` است.
- هنگام جایگزینی یک کلید، مقدار قبلی به‌صورت خودکار آزاد می‌شود.
- `json_value_free` مقدار و تمام اعضای تحت مالکیت آن را به‌صورت بازگشتی آزاد می‌کند.
- رشتهٔ خروجی `json_stringify` با حافظهٔ heap ساخته می‌شود و باید با `free()` آزاد شود.

یک اشاره‌گر `JsonValue *` را در چند container قرار ندهید؛ یک اشاره‌گر را حتی دوبار در یک container نیز درج نکنید. ساختار مالکیت کتابخانه درختی است و reference counting ندارد. عمق تو‌در‌تویی parser نیز حداکثر ۵۱۲ سطح است.

## ساختار پروژه

```text
include/json.h       هدر عمومی و API
src/                 parser، lexer، مدل داده و serializer
tests/               تست‌های خودکار
examples/            مثال‌های آموزشی
doc/                 مستندات انگلیسی و فارسی
```

## مجوز

پروژه تحت مجوز MIT منتشر شده است. جزئیات در فایل `LICENSE`.
