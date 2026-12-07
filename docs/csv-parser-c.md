# csv-parser-c: Documentation

Version 1.0.0 · MIT License · Author: CodeSamuri84 · Repository: https://github.com/CodeSamuri84/csv-parser-c

## Overview

`csv-parser-c` is a small, dependency-free library for **reading and writing CSV files** in C. It is plain C99 (built as C17 by default), has no global state, and is implemented in roughly 400 lines of code.

Reading is **streaming**: rows are read one at a time, so memory use depends on the size of a single row, not on the size of the whole file.

## Features

- Streaming API: rows are read one at a time.
- Quoted fields: embedded delimiters, escaped quotes (`""`) and embedded newlines.
- Reads `LF`, `CRLF` and lone `CR` line endings.
- Any single-character delimiter: `,` `;` `\t` `|` and so on.
- No dependencies and no global state.
- A writer for producing CSV files.

## Quick start

The example below writes a file and reads it back:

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
    if (csv_reader_error(r)[0] != '\0')   /* NULL = EOF or error */
        fprintf(stderr, "error: %s\n", csv_reader_error(r));

    csv_reader_close(r);
    return 0;
}
```

A longer example is in `examples/main.c`. It uses both the row-based and the field-by-field writer API.

## Building

**Requirements:** CMake 3.25 or newer and a C compiler. The presets use Ninja.

```sh
git clone https://github.com/CodeSamuri84/csv-parser-c.git
cd csv-parser-c

make test    # configure + build + run the tests (debug)
make run     # run the example program
make clean   # remove the build directory
```

Without `make` or Ninja, plain CMake works too:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

### CMake options

| Option | Description |
| --- | --- |
| `CSV_BUILD_EXAMPLES` | Build the example program (`csv_example`) |
| `CSV_BUILD_TESTS` | Build and register the tests (`csv_tests`) |
| `CSV_INSTALL` | Generate install rules |

All three default to ON only when `csv` is the top-level project. If you pull it into your own project with `add_subdirectory`, the examples and tests are not built.

## Using it in your project

### 1. With CMake

```cmake
add_subdirectory(csv-parser-c)
target_link_libraries(my_app PRIVATE csv::csv)
```

### 2. Install system-wide

```sh
cmake --install build --prefix /usr/local
```

This installs `libcsv.a` and `csv.h`; then link with `-lcsv`.

### 3. Copy the files

Copy `include/csv.h` and the four `.c` files in `src/` into your project and compile them with it.

## API reference

Everything is declared in `include/csv.h`. The header is wrapped in `extern "C"`, so it can be used from C++ as well.

### Reader

| Function | Description |
| --- | --- |
| `CsvReader *csv_reader_open(path, delimiter)` | Open a file. Returns `NULL` if it can't be opened, on allocation failure, or if the delimiter is invalid. |
| `void csv_reader_close(r)` | Close the reader and free its memory. `NULL` is allowed. |
| `char **csv_reader_next(r)` | Next row as an array of strings, or `NULL` at end of file or on error. |
| `size_t csv_reader_field_count(r)` | Number of fields in the row last returned. |
| `const char *csv_reader_error(r)` | Last error message; an empty string if there was none. |

### Writer

| Function | Description |
| --- | --- |
| `CsvWriter *csv_writer_open(path, delimiter, quote_all)` | Create or truncate a file. If `quote_all` is non-zero, every field is quoted; otherwise only fields that need it. |
| `void csv_writer_close(w)` | Flush, close and free. `NULL` is allowed. |
| `int csv_writer_write_row(w, fields, n)` | Write a whole row. Returns `0` on success, `-1` on error. |
| `int csv_writer_write_field(w, field)` | Write one field (`NULL` is written as an empty field). |
| `int csv_writer_end_row(w)` | Finish the current row. |
| `const char *csv_writer_error(w)` | Last error message. |

### Building a row field by field

```c
csv_writer_write_field(w, "Carol");
csv_writer_write_field(w, "Berlin");
csv_writer_write_field(w, "");
csv_writer_end_row(w);
```

## Behavior notes

- **Lifetime:** the array returned by `csv_reader_next()` and the strings in it belong to the reader. They are valid only until the next call to `csv_reader_next()` or `csv_reader_close()`. Copy anything you need to keep.
- **End of file vs. error:** both return `NULL`. Check `csv_reader_error()`: it is an empty string at a normal end of file.
- **Blank lines are skipped.** As a result, a row with a single empty field (written as an empty line) is not read back.
- **Ragged rows are allowed.** Rows may have different numbers of fields; use `csv_reader_field_count()` for each row.
- **Quotes:** a field counts as quoted only if it starts with `"`. A `"` in the middle of an unquoted field is kept as-is. A quoted field that is never closed is reported as `unterminated quoted field`.
- **Delimiter:** must not be `\0`, `"`, `\n` or `\r`.
- **Encoding:** bytes are passed through unchanged, so UTF-8 works. A UTF-8 BOM at the start of a file is **not** removed.
- **NUL bytes:** a NUL (`\0`) byte inside a row is an error (`embedded NUL byte`) instead of silently cutting the row. `csv_reader_next()` returns `NULL`, and the reader stops: later calls keep returning `NULL`, and `csv_reader_error()` keeps the message.
- **Line endings on output:** the writer always ends rows with `\n`.
- **Row size:** one whole row (including multi-line quoted fields) is held in memory while it is parsed.
- **Thread safety:** there is no global state, so separate readers and writers can be used from separate threads. A single reader or writer must not be shared between threads without locking.

## Internals

Reading happens in two stages:

1. **Read a logical line** (`csv_read_logical_line`): one row is read from the file into a buffer. Because a newline inside a quoted field is part of the field, this stage uses `csv_state_next()` to tell whether a newline is inside quotes.
2. **Parse the line** (`csv_parse_line`): the buffer is parsed in place by a four-state machine.

The four states:

| State | Meaning |
| --- | --- |
| `FIELD_START` | Start of a field |
| `IN_FIELD` | Inside an unquoted field |
| `IN_QUOTED` | Inside a quoted field |
| `QUOTE_IN_QUOTED` | After a `"` inside a quoted field: either an escaped quote or the end of the field |

The returned fields are pointers into the row buffer itself, so no extra copies are made. This is why the returned data is only valid until the next row is read.

**Maintenance note:** the state machine in `csv_parse_line()` (`csv_parser.c`) and `csv_state_next()` (`csv_util.c`) must always stay in sync. If you change one, review the other.

Initial buffer sizes, from `csv_internal.h`:

| Constant | Value | Purpose |
| --- | --- | --- |
| `CSV_INITIAL_LINE_CAP` | 256 | Initial capacity of the line buffer |
| `CSV_INITIAL_FIELD_CAP` | 16 | Initial capacity of the fields array |
| `CSV_ERR_LEN` | 256 | Size of the error message buffer |

## Project layout

```
include/csv.h          public API
src/csv_reader.c       reader open/close and csv_reader_next
src/csv_parser.c       row-parsing state machine
src/csv_writer.c       writer implementation
src/csv_util.c         helpers (buffers, errors, delimiter validation)
src/csv_internal.h     private definitions (structs and constants)
examples/main.c        example program
tests/test_csv.c       tests (run with ctest)
CMakeLists.txt         build definition
CMakePresets.json      debug / release presets
Makefile               wrapper for the CMake commands
.github/workflows/     CI
```

## Testing and CI

Tests live in `tests/test_csv.c` and cover 12 cases: basics, line endings, quoting, blank lines, stray quotes, unterminated quotes, custom delimiters, very large rows, writer round-trip, writer output format, open failures, and empty files.

The GitHub Actions workflow (`ci.yml`) builds the project with CMake on `ubuntu-latest` and runs `ctest` on every push and pull request to `main`.

## Contributing

Run `make test` before submitting a change. The library is compiled with `-Wall -Wextra -Wpedantic` (GCC/Clang) or `/W4` (MSVC), so new code should not add warnings.

## License

Released under the [MIT License](https://github.com/CodeSamuri84/csv-parser-c/blob/main/LICENSE). Copyright (c) 2026 CodeSamuri84.
