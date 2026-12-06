#ifndef CSV_INTERNAL_H
#define CSV_INTERNAL_H

#include "csv.h"

#include <stddef.h>

#define CSV_INITIAL_LINE_CAP  256
#define CSV_INITIAL_FIELD_CAP 16
#define CSV_ERR_LEN           256


struct CsvReader {
    FILE   *fp;
    char    delimiter;

    char   *linebuf;
    size_t  linelen;
    size_t  linecap;

    char  **fields;
    size_t  field_count;
    size_t  field_cap;

    char    error[CSV_ERR_LEN];
    int     eof;
};

struct CsvWriter {
    FILE   *fp;
    char    delimiter;
    int     quote_all;
    int     field_in_row;
    char    error[CSV_ERR_LEN];
};

/* Scanner states. csv_parse_line() (csv_parser.c) uses the same four states;
 * csv_read_logical_line() uses csv_state_next() to know whether a newline is
 * inside a quoted field. Keep both in sync. */
typedef enum {
    CSV_ST_FIELD_START,
    CSV_ST_IN_FIELD,
    CSV_ST_IN_QUOTED,
    CSV_ST_QUOTE_IN_QUOTED
} CsvState;

CsvState csv_state_next(CsvState s, char c, char delim);
int      csv_delimiter_valid(char delim);

void csv_set_error(char *buf, size_t len, const char *msg);

int csv_buf_append(CsvReader *r, char c);
int csv_buf_reserve(CsvReader *r, size_t extra);
int csv_fields_push(CsvReader *r, char *p);
int csv_read_logical_line(CsvReader *r);
int csv_parse_line(CsvReader *r);

#endif