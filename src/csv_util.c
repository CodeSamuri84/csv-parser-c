#include "csv_internal.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void csv_set_error(char *buf, size_t len, const char *msg) {
    if (len == 0) {
        return;
    }

    snprintf(buf, len, "%s", msg ? msg : "");
}

int csv_buf_reserve(CsvReader *r, size_t extra) {
    size_t need = r->linelen + extra + 1; // [extra new char] + 1 [ ... ,'\0']
    if (need <= r->linecap) {
        return 0;
    }

    size_t new_cap = r->linecap ? r->linecap : CSV_INITIAL_LINE_CAP;
    while (new_cap < need) {
        if (new_cap > (SIZE_MAX / 2)) {
            csv_set_error(r->error, CSV_ERR_LEN, "line buffer overflow");
            return -1;
        }
        new_cap *= 2;
    }

    char *p = realloc(r->linebuf, new_cap * sizeof(*p));
    if (p == NULL) {
        csv_set_error(r->error, CSV_ERR_LEN, "out of memory");
        return -1;
    }

    r->linebuf = p;
    r->linecap = new_cap;

    return 0;
}

int csv_buf_append(CsvReader *r, char c) {
    if (csv_buf_reserve(r, 1) < 0) {
        return -1;
    }
    r->linebuf[r->linelen++] = c;
    return 0;
}

int csv_fields_push(CsvReader *r, char *p) {
    if (r->field_count >= r->field_cap) {
        size_t new_cap = r->field_cap ? r->field_cap * 2 : CSV_INITIAL_FIELD_CAP;
        char **np = realloc(r->fields, new_cap * sizeof(*np));
        if (np == NULL) {
            csv_set_error(r->error, CSV_ERR_LEN, "out of memory (fields)");
            return -1;
        } 
        r->fields = np;
        r->field_cap = new_cap;
    }
    r->fields[r->field_count++] = p;
    return 0;
}

CsvState csv_state_next(CsvState s, char c, char delim) {
    switch (s) {
        case CSV_ST_FIELD_START:
            if (c == '"')   return CSV_ST_IN_QUOTED;
            if (c == delim) return CSV_ST_FIELD_START;
            return CSV_ST_IN_FIELD;
        case CSV_ST_IN_FIELD:
            return (c == delim) ? CSV_ST_FIELD_START : CSV_ST_IN_FIELD;
        case CSV_ST_IN_QUOTED:
            return (c == '"') ? CSV_ST_QUOTE_IN_QUOTED : CSV_ST_IN_QUOTED;
        case CSV_ST_QUOTE_IN_QUOTED:
            if (c == '"')   return CSV_ST_IN_QUOTED;
            if (c == delim) return CSV_ST_FIELD_START;
            return CSV_ST_IN_FIELD;
    }
    return s;
}

int csv_delimiter_valid(char delim) {
    return delim != '\0' && delim != '"' && delim != '\n' && delim != '\r';
}

int csv_read_logical_line(CsvReader *r) {
    r->linelen = 0;
    r->eof     = 0;

    CsvState state   = CSV_ST_FIELD_START;
    int      started = 0;

    while (1) {
        int c = fgetc(r->fp);
        if (c == EOF) {
            if (ferror(r->fp)) {
                csv_set_error(r->error, CSV_ERR_LEN, "read error");
                return -1;
            }
            r->eof = 1;
            if (!started) {
                return 0;
            }
            break;
        }
        started = 1;

        /* The parser works on the line as a C string, so a NUL byte would
         * silently cut off the rest of the row. Report it instead. We stop
         * reading (eof = 1) because the stream is now in the middle of a row. */
        if (c == '\0') {
            csv_set_error(r->error, CSV_ERR_LEN, "embedded NUL byte");
            r->eof = 1;
            return -1;
        }

        /* A line ends at LF, CRLF or a lone CR, unless we are inside a quoted field. */
        if (state != CSV_ST_IN_QUOTED) {
            if (c == '\n') break;
            if (c == '\r') {
                int n = fgetc(r->fp);
                if (n != '\n' && n != EOF) ungetc(n, r->fp);
                break;
            }
        }

        if (csv_buf_append(r, (char)c) < 0) {
            return -1;
        }
        state = csv_state_next(state, (char)c, r->delimiter);
    }

    if (csv_buf_reserve(r, 0) < 0) {
        return -1;
    }
    r->linebuf[r->linelen] = '\0';
    return 1;
}
