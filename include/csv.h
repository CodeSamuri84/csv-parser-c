#ifndef CSV_H
#define CSV_H

#include <stddef.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CsvReader CsvReader;
typedef struct CsvWriter CsvWriter;

/* ---------------------------------------------------------------- Reader */

/* Open `path` for reading. Returns NULL if the file cannot be opened, on
 * allocation failure, or if `delimiter` is one of '\0', '"', '\n', '\r'. */
CsvReader*  csv_reader_open(const char *path, char delimiter);
void        csv_reader_close(CsvReader *r);

/* Read the next row. Returns an array of NUL-terminated fields; the number of
 * fields is csv_reader_field_count(). The array and the strings are owned by
 * the reader and stay valid only until the next call to csv_reader_next() or
 * csv_reader_close(). Blank lines are skipped.
 *
 * Returns NULL at end of file or on error: check csv_reader_error() -- it is an
 * empty string at a normal end of file. */
char**      csv_reader_next(CsvReader *r);
size_t      csv_reader_field_count(const CsvReader *r);
const char* csv_reader_error(const CsvReader *r);

/* ---------------------------------------------------------------- Writer */

/* Open `path` for writing (the file is truncated). If `quote_all` is non-zero
 * every field is quoted; otherwise only fields that need it are. Returns NULL
 * on failure or if `delimiter` is one of '\0', '"', '\n', '\r'. */
CsvWriter*  csv_writer_open(const char *path, char delimiter, int quote_all);
void        csv_writer_close(CsvWriter *w);

/* Write a whole row of `n` fields, followed by a newline. Returns 0 on
 * success, -1 on error (see csv_writer_error()). */
int         csv_writer_write_row(CsvWriter *w, const char **fields, size_t n);

/* Build a row field by field: call write_field() once per field, then
 * end_row(). A NULL field is written as an empty field. */
int         csv_writer_write_field(CsvWriter *w, const char *field);
int         csv_writer_end_row(CsvWriter *w);
const char* csv_writer_error(const CsvWriter *w);

#ifdef __cplusplus
}
#endif

#endif
