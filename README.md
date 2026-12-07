# csv

[![CI](https://github.com/CodeSamuri84/csv-parser-c/actions/workflows/ci.yml/badge.svg)](https://github.com/CodeSamuri84/csv-parser-c/actions/workflows/ci.yml)

A small, dependency-free CSV reader and writer for C.

- Streaming API: rows are read one at a time, so memory use depends on the size of a single row, not the whole file
- Handles quoted fields: embedded delimiters, escaped quotes (`""`) and embedded newlines
- Reads `LF`, `CRLF` and lone `CR` line endings
- Any single-character delimiter (`,` `;` `\t` `|` ...)
- No dependencies and no global state; plain C99 (built as C17 by default)

## Quick start

```c
#include "csv.h"
#include <stdio.h>

int main(void) {
    /* write */
    CsvWriter *w = csv_writer_open("people.csv", ',', 0);
    const char *header[] = { "name", "city" };
    const char *row[]    = { "Alice", "Paris, France" };
    csv_writer_write_row(w, header, 2);
    csv_writer_write_row(w, row, 2);
    csv_writer_close(w);

    /* read */
    CsvReader *r = csv_reader_open("people.csv", ',');
    if (!r) return 1;

    char **fields;
    while ((fields = csv_reader_next(r)) != NULL) {
        for (size_t i = 0; i < csv_reader_field_count(r); i++)
            printf("[%s] ", fields[i]);
        printf("\n");
    }
    if (csv_reader_error(r)[0] != '\0')        /* NULL = EOF *or* error */
        fprintf(stderr, "error: %s\n", csv_reader_error(r));

    csv_reader_close(r);
    return 0;
}
```

A longer example is in [`examples/main.c`](examples/main.c).

## Building

Requires CMake 3.25+ and a C compiler. The presets use [Ninja](https://ninja-build.org/).

```sh
git clone https://github.com/CodeSamuri84/csv-parser-c.git
cd csv-parser-c

make test          # configure + build + run the tests (debug)
make run           # run the example
```

Without `make`/Ninja, plain CMake works too:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

## Using it in your project

**CMake (`add_subdirectory` or `FetchContent`)**

```cmake
add_subdirectory(csv)
target_link_libraries(my_app PRIVATE csv::csv)
```

Examples and tests are only built when `csv` is the top-level project.
They can be switched with `-DCSV_BUILD_EXAMPLES=ON/OFF` and `-DCSV_BUILD_TESTS=ON/OFF`.

**Install**

```sh
cmake --install build --prefix /usr/local
```

This installs `libcsv.a` and `csv.h`; then link with `-lcsv`.

**Copy the files**

Copy `include/csv.h` and everything in `src/` into your project and compile the four `.c` files.

## API

Everything is declared in [`include/csv.h`](include/csv.h).

### Reader

| Function | Description |
| --- | --- |
| `CsvReader *csv_reader_open(path, delimiter)` | Open a file. Returns `NULL` if it can't be opened or the delimiter is invalid. |
| `void csv_reader_close(r)` | Close the reader and free its memory. `NULL` is allowed. |
| `char **csv_reader_next(r)` | Next row as an array of strings, or `NULL` at end of file / on error. |
| `size_t csv_reader_field_count(r)` | Number of fields in the row last returned. |
| `const char *csv_reader_error(r)` | Last error message; an empty string if there was none. |

### Writer

| Function | Description |
| --- | --- |
| `CsvWriter *csv_writer_open(path, delimiter, quote_all)` | Create/truncate a file. `quote_all != 0` quotes every field. |
| `void csv_writer_close(w)` | Flush, close and free. `NULL` is allowed. |
| `int csv_writer_write_row(w, fields, n)` | Write a whole row. Returns `0` on success, `-1` on error. |
| `int csv_writer_write_field(w, field)` | Write one field (`NULL` is written as empty). |
| `int csv_writer_end_row(w)` | Finish the current row. |
| `const char *csv_writer_error(w)` | Last error message. |

## Behavior notes

- **Lifetime:** the array returned by `csv_reader_next()` and the strings in it belong to the reader. They are valid only until the next call to `csv_reader_next()` or `csv_reader_close()`. Copy anything you need to keep.
- **End of file vs. error:** both return `NULL`. Check `csv_reader_error()`: it is empty at a normal end of file.
- **Blank lines are skipped.** Consequently a row with a single empty field (written as an empty line) is not read back.
- **Ragged rows are allowed.** Rows may have different numbers of fields; use `csv_reader_field_count()` for each row.
- **Quotes:** a field is quoted only if it starts with `"`. A `"` in the middle of an unquoted field is kept as-is. A quoted field that is never closed is reported as `unterminated quoted field`.
- **Delimiter:** must not be `\0`, `"`, `\n` or `\r`.
- **Encoding:** bytes are passed through unchanged, so UTF-8 works. A UTF-8 BOM at the start of a file is *not* removed.
- **NUL bytes:** a NUL (`\0`) byte inside a row is an error (`embedded NUL byte`), not silently dropped. `csv_reader_next()` returns `NULL` and the reader stops: further calls keep returning `NULL`.
- **Line endings:** the writer always ends rows with `\n`.
- **Row size:** one whole row (including multi-line quoted fields) is held in memory while it is parsed.
- **Thread safety:** there is no global state, so separate readers/writers can be used from separate threads. A single reader or writer must not be shared without locking.

## Project layout

```
include/csv.h        public API
src/                 implementation (csv_internal.h is private)
examples/main.c      example program
tests/test_csv.c     tests (run with ctest)
CMakeLists.txt       build definition
CMakePresets.json    debug / release presets
```

## Full docs
[English](docs/csv-parser-c.md)
[Persian](docs/csv-parser-c.fa.md)

## License

[MIT](LICENSE)
