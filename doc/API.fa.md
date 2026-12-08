# مرجع API

تعریف‌های عمومی کتابخانه در `include/json.h` قرار دارند. برای استفاده:

```c
#include "json.h"
```

## مدل داده

`JsonValue` یک نوع opaque است که در heap ساخته می‌شود. نوع هر مقدار یکی از موارد زیر است:

- `JSON_NULL`
- `JSON_BOOLEAN`
- `JSON_NUMBER_INTEGER`
- `JSON_NUMBER_UNSIGNED`
- `JSON_NUMBER_FLOAT`
- `JSON_STRING`
- `JSON_ARRAY`
- `JSON_OBJECT`

برای دریافت نام متنی نوع از `json_value_type_name()` استفاده کنید.

## سازنده‌ها

تمام سازنده‌ها در صورت موفقیت اشاره‌گر و در صورت شکست تخصیص حافظه `NULL` برمی‌گردانند. همچنین `json_new_string(NULL)` برابر `NULL` است.

| تابع | کاربرد |
|---|---|
| `json_new_null()` | ساخت null |
| `json_new_bool(int)` | ساخت boolean |
| `json_new_number_integer(long long)` | ساخت عدد صحیح علامت‌دار |
| `json_new_number_unsigned(size_t)` | ساخت عدد صحیح بدون علامت |
| `json_new_number_float(double)` | ساخت عدد اعشاری |
| `json_new_string(const char *)` | ساخت رشته؛ ورودی کپی می‌شود |
| `json_new_array()` | ساخت آرایهٔ خالی |
| `json_new_object()` | ساخت object خالی |

سازندهٔ اعشاری `double` می‌پذیرد؛ اما serializer برای NaN و بی‌نهایت خروجی تولید نمی‌کند، چون این مقادیر در JSON استاندارد معتبر نیستند.

## آرایه‌ها و objectها

### آرایه

- `json_array_push(array, value)` مقدار را به انتهای آرایه اضافه می‌کند؛ در موفقیت `0` و در خطا `-1` برمی‌گرداند.
- `json_array_size(array)` تعداد اعضا را برمی‌گرداند؛ ورودی نامعتبر نتیجهٔ `0` دارد.
- `json_array_get(array, index)` اشاره‌گر قرضی به عضو یا در صورت خارج بودن اندیس `NULL` برمی‌گرداند.

### Object

- `json_object_set(object, key, value)` یک عضو درج یا جایگزین می‌کند:
  - `0`: کلید جدید درج شد.
  - `1`: مقدار کلید موجود جایگزین شد.
  - `-1`: ورودی نامعتبر یا خطای تخصیص حافظه.
- `json_object_get(object, key)` اشاره‌گر قرضی به مقدار یا در صورت نبود کلید `NULL` برمی‌گرداند.

پس از موفقیت `push` یا `set`، مالکیت مقدار به container منتقل می‌شود. در صورت شکست، مالکیت منتقل نمی‌شود. جایگزینی عضو، مقدار قبلی را آزاد می‌کند. کلیدها و رشته‌ها کپی می‌شوند.

یک اشاره‌گر مقدار را بیش از یک بار، حتی در یک container، درج نکنید و چرخهٔ مالکیت ایجاد نکنید. parser عمق بیشتر از ۵۱۲ سطح را رد می‌کند.

## توابع دریافت مقدار

Getterها در صورت دریافت `NULL` یا نوع اشتباه، مقدار پیش‌فرض برمی‌گردانند:

| تابع | خروجی |
|---|---|
| `json_get_bool(v)` | صفر یا یک |
| `json_get_integer(v)` | عدد صحیح علامت‌دار، در غیر این صورت صفر |
| `json_get_unsigned(v)` | عدد صحیح بدون علامت، در غیر این صورت صفر |
| `json_get_float(v)` | عدد اعشاری؛ اعداد صحیح به `double` تبدیل می‌شوند؛ در غیر این صورت `0.0` |
| `json_get_string(v)` | اشاره‌گر رشتهٔ قرضی یا `NULL` |

اشاره‌گر برگشتی از `json_get_string()`، `json_object_get()` و `json_array_get()` قرضی است؛ آن را جداگانه آزاد نکنید. با آزاد شدن یا جایگزینی مقدار مالک، این اشاره‌گر نامعتبر می‌شود.

## تجزیهٔ JSON

```c
JsonError error;
JsonValue *root = json_parse("{\"enabled\":true}", &error);
if (!root) {
    fprintf(stderr, "%zu:%zu: %s\n",
            error.line, error.column, error.message);
}
```

- `json_parse(text, error)` یک رشتهٔ NUL-terminated را تجزیه می‌کند.
- `json_parse_file(filename, error)` فایل را در حالت باینری می‌خواند و تجزیه می‌کند.
- هر دو در موفقیت مقدار ریشه و در شکست `NULL` برمی‌گردانند.
- پارامتر `error` می‌تواند `NULL` باشد. اگر ارسال شود، پیش از شروع پاک می‌شود و در صورت امکان شامل خط، ستون و پیام خطا خواهد بود.
- خطاهای ورودی/خروجی فایل در `message` گزارش می‌شوند و ممکن است خط و ستون صفر بمانند.

فقط JSON استاندارد پذیرفته می‌شود. comment، ویرگول انتهایی، عدد نامعتبر، escape نامعتبر و دادهٔ غیر whitespace پس از مقدار اصلی رد می‌شوند.

## تولید JSON

- `json_stringify(value, indent)` یک رشتهٔ NUL-terminated جدید در heap برمی‌گرداند؛ آزادسازی آن بر عهدهٔ فراخواننده و با `free()` است.
- `json_dump(stream, value, indent)` در `FILE *` می‌نویسد؛ در موفقیت `0` و در خطا `-1` می‌دهد.
- مقدار `indent == 0` خروجی فشرده می‌سازد. عدد مثبت تعداد فاصله‌های هر سطح تو رفتگی است.

رشته‌ها مطابق JSON escape می‌شوند. اعداد اعشاری با دقت مناسب برای round-trip از نوع `double` نوشته می‌شوند. serializer برای عمق تو در تو محدودیت ایمنی دارد.

## مدیریت حافظه

برای هر ریشهٔ مستقل که مالک آن هستید، دقیقاً یک بار `json_value_free(root)` را فراخوانی کنید. این تابع فرزندان را نیز بازگشتی آزاد می‌کند. مقدار برگشتی از `json_object_get()` یا `json_array_get()` قرضی است و نباید جداگانه آزاد شود.

## اتصال به پروژهٔ CMake

```cmake
add_subdirectory(path/to/json-parser-c)
target_link_libraries(your_target PRIVATE json_parser)
```

دایرکتوری include عمومی به‌صورت خودکار از طریق target به پروژهٔ مصرف‌کننده منتقل می‌شود.
