#include "csv_internal.h"
#include <stdlib.h>
#include <string.h>

CsvReader* csv_reader_open(const char *path, char delimiter) {
    if (!path || !csv_delimiter_valid(delimiter)) return NULL;
    CsvReader *r = calloc(1, sizeof(*r));
    if (!r) return NULL;

    r->fp = fopen(path, "rb");
    if (!r->fp) { free(r); return NULL; }

    r->delimiter = delimiter;
    r->linecap   = CSV_INITIAL_LINE_CAP;
    r->linebuf   = malloc(r->linecap);
    if (!r->linebuf) {
        fclose(r->fp);
        free(r);
        return NULL;
    }

    r->field_cap = CSV_INITIAL_FIELD_CAP;
    r->fields    = malloc(r->field_cap * sizeof(char*));
    if (!r->fields) {
        free(r->linebuf);
        fclose(r->fp);
        free(r);
        return NULL;
    }

    r->error[0] = '\0';
    return r;
}

void csv_reader_close(CsvReader *r) {
    if (!r) return;
    if (r->fp)      fclose(r->fp);
    free(r->linebuf);
    free(r->fields);
    free(r);
}

char** csv_reader_next(CsvReader *r) {
    if (!r || r->eof) return NULL;
    r->error[0] = '\0';

    for (;;) {
        int rc = csv_read_logical_line(r);
        if (rc <= 0) return NULL;          /* EOF (0) or error (<0) */
        if (r->linelen == 0) continue;     /* skip blank lines */

        if (csv_parse_line(r) < 0) return NULL;
        if (r->field_count == 0)   continue;

        return r->fields;
    }
}

size_t csv_reader_field_count(const CsvReader *r) {
    return r ? r->field_count : 0;
}

const char* csv_reader_error(const CsvReader *r) {
    return r ? r->error : "";
}