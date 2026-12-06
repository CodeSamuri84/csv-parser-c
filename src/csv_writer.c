#include "csv_internal.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

CsvWriter* csv_writer_open(const char *path, char delimiter, int quote_all) {
    if (!path || !csv_delimiter_valid(delimiter)) return NULL;
    CsvWriter *w = calloc(1, sizeof(*w));
    if (!w) return NULL;
    w->fp = fopen(path, "wb");
    if (!w->fp) { free(w); return NULL; }
    w->delimiter  = delimiter;
    w->quote_all  = quote_all;
    w->field_in_row = 0;
    w->error[0]   = '\0';
    return w;
}

void csv_writer_close(CsvWriter *w) {
    if (!w) return;
    if (w->fp) fclose(w->fp);
    free(w);
}

static int needs_quote(const char *f, char delim, int force) {
    if (force) return 1;
    for (const char *p = f; *p; p++) {
        if (*p == delim || *p == '"' || *p == '\n' || *p == '\r')
            return 1;
    }
    return 0;
}

int csv_writer_write_field(CsvWriter *w, const char *field) {
    if (!w || !w->fp) return -1;
    if (!field) field = "";

    if (w->field_in_row) {
        if (fputc(w->delimiter, w->fp) == EOF) goto ioerr;
    }

    int q = needs_quote(field, w->delimiter, w->quote_all);
    if (q && fputc('"', w->fp) == EOF) goto ioerr;
    for (const char *p = field; *p; p++) {
        if (*p == '"') {
            if (fputc('"', w->fp) == EOF) goto ioerr;  /* escape */
        }
        if (fputc(*p, w->fp) == EOF) goto ioerr;
    }
    if (q && fputc('"', w->fp) == EOF) goto ioerr;

    w->field_in_row = 1;
    return 0;

ioerr:
    csv_set_error(w->error, CSV_ERR_LEN, "write error");
    return -1;
}

int csv_writer_end_row(CsvWriter *w) {
    if (!w || !w->fp) return -1;
    if (fputc('\n', w->fp) == EOF) {
        csv_set_error(w->error, CSV_ERR_LEN, "write error");
        return -1;
    }
    w->field_in_row = 0;
    return 0;
}

int csv_writer_write_row(CsvWriter *w, const char **fields, size_t n) {
    if (!w) return -1;
    w->field_in_row = 0;
    for (size_t i = 0; i < n; i++) {
        if (csv_writer_write_field(w, fields[i]) < 0) return -1;
    }
    return csv_writer_end_row(w);
}

const char* csv_writer_error(const CsvWriter *w) {
    return w ? w->error : "";
}