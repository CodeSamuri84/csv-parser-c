# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - 2026-12-07

First release.

### Added

- **Reader:** streaming CSV reader (`csv_reader_open`, `csv_reader_next`, `csv_reader_field_count`, `csv_reader_error`, `csv_reader_close`). Rows are read one at a time, so memory use depends on the size of a single row, not on the size of the file.
- **Writer:** CSV writer (`csv_writer_open`, `csv_writer_write_row`, `csv_writer_write_field`, `csv_writer_end_row`, `csv_writer_error`, `csv_writer_close`) with an optional `quote_all` mode.
- Quoted fields: embedded delimiters, escaped quotes (`""`) and embedded newlines.
- `LF`, `CRLF` and lone `CR` line endings.
- Any single-character delimiter.
- Blank lines are skipped; rows with different numbers of fields are allowed.
- A NUL byte inside a row is reported as an error (`embedded NUL byte`) instead of silently cutting the row. The reader stops after this error.
- CMake build with `csv::csv` target, install rules, debug/release presets and a `Makefile` wrapper.
- Test suite (13 tests, run with `ctest`) and an example program.
- Continuous integration on Ubuntu, macOS and Windows (Debug and Release), plus AddressSanitizer and UndefinedBehaviorSanitizer runs with GCC and Clang.
- Documentation in English and Persian (`docs/`).

[1.0.0]: https://github.com/CodeSamuri84/csv-parser-c/releases/tag/v1.0.0
