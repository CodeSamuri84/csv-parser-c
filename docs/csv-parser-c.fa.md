# csv-parser-c — مستندات پروژه

نسخه ۱.۰.۰ · مجوز MIT · نویسنده: CodeSamuri84 · مخزن: https://github.com/CodeSamuri84/csv-parser-c

## معرفی

`csv-parser-c` یک کتابخانهٔ کوچک و بدون وابستگی برای **خواندن و نوشتن فایل‌های CSV** در زبان C است. کد با استاندارد C99 سازگار است و به‌صورت پیش‌فرض با C17 کامپایل می‌شود. کتابخانه حالت سراسری (global state) ندارد و در حدود ۴۰۰ خط کد پیاده‌سازی شده است.

خواندن به‌صورت **جریانی (streaming)** انجام می‌شود: هر بار یک ردیف خوانده می‌شود، پس مصرف حافظه به اندازهٔ بزرگ‌ترین ردیف است، نه کل فایل.

## ویژگی‌ها

- API جریانی؛ ردیف‌ها یکی‌یکی خوانده می‌شوند.
- پشتیبانی از فیلدهای داخل کوتیشن: جداکننده در داخل فیلد، کوتیشن escape‌شده (`""`) و خط جدید داخل فیلد.
- پشتیبانی از پایان خط‌های `LF`، `CRLF` و `CR` تنها.
- هر جداکنندهٔ تک‌کاراکتری: `,` `;` `\t` `|` و غیره.
- بدون وابستگی و بدون حالت سراسری.
- دارای نویسنده (writer) برای تولید فایل CSV.

## شروع سریع

مثال زیر یک فایل می‌نویسد و سپس آن را می‌خواند:

```c
#include "csv.h"
#include <stdio.h>

int main(void) {
    /* نوشتن */
    CsvWriter *w = csv_writer_open("people.csv", ',', 0);
    const char *header[] = { "name", "city" };
    const char *row[]    = { "Alice", "Paris, France" };
    csv_writer_write_row(w, header, 2);
    csv_writer_write_row(w, row, 2);
    csv_writer_close(w);

    /* خواندن */
    CsvReader *r = csv_reader_open("people.csv", ',');
    if (!r) return 1;

    char **fields;
    while ((fields = csv_reader_next(r)) != NULL) {
        for (size_t i = 0; i < csv_reader_field_count(r); i++)
            printf("[%s] ", fields[i]);
        printf("\n");
    }
    if (csv_reader_error(r)[0] != '\0')   /* NULL یعنی پایان فایل یا خطا */
        fprintf(stderr, "error: %s\n", csv_reader_error(r));

    csv_reader_close(r);
    return 0;
}
```

یک مثال کامل‌تر در `examples/main.c` وجود دارد؛ این برنامه هم از API ردیفی و هم از API فیلد‌به‌فیلد استفاده می‌کند.

## ساخت و اجرا

**پیش‌نیازها:** CMake نسخهٔ ۳.۲۵ یا بالاتر و یک کامپایلر C. پریست‌ها از Ninja استفاده می‌کنند.

```sh
git clone https://github.com/CodeSamuri84/csv-parser-c.git
cd csv-parser-c

make test    # configure + build + اجرای تست‌ها (debug)
make run     # اجرای برنامهٔ نمونه
make clean   # پاک کردن پوشهٔ build
```

اگر `make` یا Ninja ندارید، با CMake خالص هم می‌شود:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

### گزینه‌های CMake

| گزینه | توضیح |
| --- | --- |
| `CSV_BUILD_EXAMPLES` | ساخت برنامهٔ نمونه (`csv_example`) |
| `CSV_BUILD_TESTS` | ساخت و ثبت تست‌ها (`csv_tests`) |
| `CSV_INSTALL` | ایجاد قوانین نصب |

هر سه گزینه فقط وقتی به‌صورت پیش‌فرض روشن‌اند که `csv` پروژهٔ سطح‌بالا (top-level) باشد؛ یعنی اگر آن را با `add_subdirectory` در پروژهٔ خودتان بیاورید، مثال و تست ساخته نمی‌شوند.

## استفاده در پروژهٔ خودتان

### ۱. با CMake

```cmake
add_subdirectory(csv-parser-c)
target_link_libraries(my_app PRIVATE csv::csv)
```

### ۲. نصب روی سیستم

```sh
cmake --install build --prefix /usr/local
```

این دستور `libcsv.a` و `csv.h` را نصب می‌کند و بعد با `-lcsv` لینک می‌کنید.

### ۳. کپی مستقیم فایل‌ها

فایل `include/csv.h` و هر چهار فایل `.c` داخل `src/` را در پروژهٔ خود کپی و کامپایل کنید.

## مرجع API

همهٔ توابع در `include/csv.h` تعریف شده‌اند. هدر برای استفاده از C++ هم `extern "C"` دارد.

### Reader (خواندن)

| تابع | توضیح |
| --- | --- |
| `CsvReader *csv_reader_open(path, delimiter)` | باز کردن فایل. اگر فایل باز نشود، حافظه کم باشد یا جداکننده نامعتبر باشد `NULL` برمی‌گرداند. |
| `void csv_reader_close(r)` | بستن reader و آزاد کردن حافظه. ورودی `NULL` مجاز است. |
| `char **csv_reader_next(r)` | ردیف بعدی را به‌صورت آرایه‌ای از رشته‌ها برمی‌گرداند؛ در پایان فایل یا هنگام خطا `NULL`. |
| `size_t csv_reader_field_count(r)` | تعداد فیلدهای آخرین ردیفی که برگشته است. |
| `const char *csv_reader_error(r)` | آخرین پیام خطا؛ اگر خطایی نبوده رشتهٔ خالی. |

### Writer (نوشتن)

| تابع | توضیح |
| --- | --- |
| `CsvWriter *csv_writer_open(path, delimiter, quote_all)` | ساخت یا خالی کردن فایل. اگر `quote_all` غیرصفر باشد همهٔ فیلدها داخل کوتیشن نوشته می‌شوند. |
| `void csv_writer_close(w)` | flush، بستن و آزاد کردن حافظه. ورودی `NULL` مجاز است. |
| `int csv_writer_write_row(w, fields, n)` | نوشتن یک ردیف کامل؛ `0` در صورت موفقیت و `-1` در صورت خطا. |
| `int csv_writer_write_field(w, field)` | نوشتن یک فیلد (مقدار `NULL` به‌صورت فیلد خالی نوشته می‌شود). |
| `int csv_writer_end_row(w)` | پایان دادن به ردیف جاری. |
| `const char *csv_writer_error(w)` | آخرین پیام خطا. |

### ساختن ردیف به‌صورت فیلد‌به‌فیلد

```c
csv_writer_write_field(w, "Carol");
csv_writer_write_field(w, "Berlin");
csv_writer_write_field(w, "");
csv_writer_end_row(w);
```

## نکات رفتاری مهم

- **طول عمر داده‌ها:** آرایه و رشته‌هایی که `csv_reader_next()` برمی‌گرداند متعلق به reader هستند و فقط تا فراخوانی بعدیِ `csv_reader_next()` یا `csv_reader_close()` معتبرند. هر چیزی که لازم دارید نگه دارید، کپی کنید.
- **پایان فایل یا خطا:** هر دو حالت `NULL` برمی‌گردانند. برای تشخیص، `csv_reader_error()` را بررسی کنید؛ در پایان عادی فایل، رشتهٔ خالی است.
- **خط‌های خالی نادیده گرفته می‌شوند.** در نتیجه ردیفی که فقط یک فیلد خالی دارد (و به‌صورت یک خط خالی نوشته شده) هنگام خواندن برنمی‌گردد.
- **ردیف‌های نامنظم مجازند.** ردیف‌ها می‌توانند تعداد فیلد متفاوت داشته باشند؛ برای هر ردیف از `csv_reader_field_count()` استفاده کنید.
- **کوتیشن:** فیلد فقط وقتی «کوتیشن‌دار» حساب می‌شود که با `"` شروع شود. یک `"` در وسط فیلد بدون کوتیشن همان‌طور که هست نگه داشته می‌شود. فیلد کوتیشن‌داری که بسته نشود با خطای `unterminated quoted field` گزارش می‌شود.
- **جداکننده:** نباید `\0`، `"`، `\n` یا `\r` باشد.
- **انکودینگ:** بایت‌ها بدون تغییر عبور داده می‌شوند، پس UTF-8 کار می‌کند. اما BOM ابتدای فایل UTF-8 **حذف نمی‌شود**.
- **بایت NUL:** وجود بایت NUL (`\0`) داخل یک ردیف خطاست (`embedded NUL byte`) و ردیف بی‌صدا بریده نمی‌شود. `csv_reader_next()` مقدار `NULL` برمی‌گرداند و reader متوقف می‌شود: فراخوانی‌های بعدی هم `NULL` می‌دهند و پیام خطا در `csv_reader_error()` می‌ماند.
- **پایان خط در خروجی:** writer همیشه ردیف‌ها را با `\n` تمام می‌کند.
- **اندازهٔ ردیف:** هنگام پارس، کل یک ردیف (شامل فیلدهای چندخطیِ داخل کوتیشن) در حافظه نگه داشته می‌شود.
- **Thread safety:** حالت سراسری وجود ندارد، پس reader و writerهای جدا را می‌توان در threadهای جدا به کار برد. اما یک reader یا writer واحد بدون قفل بین threadها مشترک نشود.

## معماری داخلی

خواندن در دو مرحله انجام می‌شود:

1. **خواندن «خط منطقی»** (`csv_read_logical_line`): یک ردیف از فایل در بافر خوانده می‌شود. چون خط جدید داخل کوتیشن بخشی از فیلد است، این مرحله با `csv_state_next()` تشخیص می‌دهد که خط جدید داخل کوتیشن است یا نه.
2. **تجزیهٔ خط** (`csv_parse_line`): بافر به‌صورت درجا (in-place) با یک ماشین حالت چهارحالته پارس می‌شود.

چهار حالت ماشین:

| حالت | معنی |
| --- | --- |
| `FIELD_START` | ابتدای یک فیلد |
| `IN_FIELD` | داخل فیلد بدون کوتیشن |
| `IN_QUOTED` | داخل فیلد کوتیشن‌دار |
| `QUOTE_IN_QUOTED` | بعد از یک `"` داخل فیلد کوتیشن‌دار؛ یا کوتیشن escape‌شده است یا پایان فیلد |

به این ترتیب فیلدها مستقیماً اشاره‌گرهایی به داخل همان بافر ردیف هستند و کپی اضافه انجام نمی‌شود. به همین دلیل دادهٔ برگشتی فقط تا ردیف بعدی معتبر است.

**نکتهٔ نگهداری:** ماشین حالتِ `csv_parse_line()` در `csv_parser.c` و تابع `csv_state_next()` در `csv_util.c` باید همیشه هماهنگ بمانند. اگر یکی تغییر کرد، دیگری را هم بازبینی کنید.

مقادیر اولیهٔ بافرها در `csv_internal.h`:

| ثابت | مقدار | کاربرد |
| --- | --- | --- |
| `CSV_INITIAL_LINE_CAP` | 256 | ظرفیت اولیهٔ بافر خط |
| `CSV_INITIAL_FIELD_CAP` | 16 | ظرفیت اولیهٔ آرایهٔ فیلدها |
| `CSV_ERR_LEN` | 256 | اندازهٔ بافر پیام خطا |

## ساختار پروژه

```
include/csv.h          API عمومی
src/csv_reader.c       باز/بستن reader و csv_reader_next
src/csv_parser.c       ماشین حالت تجزیهٔ ردیف
src/csv_writer.c       پیاده‌سازی writer
src/csv_util.c         توابع کمکی (بافرها، خطا، اعتبارسنجی جداکننده)
src/csv_internal.h     تعریف‌های خصوصی (ساختارها و ثابت‌ها)
examples/main.c        برنامهٔ نمونه
tests/test_csv.c       تست‌ها (با ctest)
CMakeLists.txt         تعریف ساخت
CMakePresets.json      پریست‌های debug و release
Makefile               میان‌بر برای دستورهای CMake
.github/workflows/     CI
```

## تست و CI

تست‌ها در `tests/test_csv.c` هستند و شامل ۱۲ مورد می‌شوند: حالت پایه، پایان خط‌ها، کوتیشن‌گذاری، خط‌های خالی، کوتیشن سرگردان، کوتیشن بسته‌نشده، جداکنندهٔ دلخواه، ردیف بسیار بزرگ، رفت‌وبرگشت (round-trip) writer، فرمت خروجی writer، خطاهای باز کردن فایل و فایل خالی.

در GitHub Actions (`ci.yml`) روی هر push و pull request به شاخهٔ `main`، پروژه روی `ubuntu-latest` با CMake ساخته می‌شود و `ctest` اجرا می‌شود.

## مشارکت

قبل از ارسال تغییر، `make test` را اجرا کنید. کد کتابخانه با `-Wall -Wextra -Wpedantic` (در GCC/Clang) یا `/W4` (در MSVC) کامپایل می‌شود، پس هشدار جدید نباید اضافه شود.

## مجوز

این پروژه تحت مجوز [MIT](https://github.com/CodeSamuri84/csv-parser-c/blob/main/LICENSE) منتشر شده است. © ۲۰۲۶ CodeSamuri84
