#include "csv_internal.h"

int csv_parse_line(CsvReader *r) {
    enum { FIELD_START, IN_FIELD, IN_QUOTED, QUOTE_IN_QUOTED } state;

    char *read  = r->linebuf;
    char *write = r->linebuf;
    r->field_count = 0;

    if (r->linelen == 0) {
        return 0;
    }

    state = FIELD_START;

    if (csv_fields_push(r, write) < 0) {
        return -1;
    }

    while (*read) {
        char c = *read++;

        switch (state) {
            case FIELD_START:
                if (c == '"') {
                    state = IN_QUOTED;
                } else if (c == r->delimiter) {
                    *write++ = '\0';
                    if (csv_fields_push(r, write) < 0) {
                        return -1;
                    }
                } else {
                    *write++ = c;
                    state = IN_FIELD;
                }
                break;
            
            case IN_FIELD:
                if (c == r->delimiter) {
                    *write++ = '\0';
                    if (csv_fields_push(r, write) < 0) {
                        return -1;
                    }
                    state = FIELD_START;
                } else {
                    *write++ = c;
                }
                break;

            case IN_QUOTED:
                if (c == '"') {
                    state = QUOTE_IN_QUOTED;
                } else {
                    *write++ = c;
                }
                break;

            case QUOTE_IN_QUOTED:
                if (c == '"') {
                    *write++ = '"';
                    state = IN_QUOTED;
                } else if (c == r->delimiter) {
                    *write++ = '\0';
                    if (csv_fields_push(r, write) < 0) {
                        return -1;
                    }
                    state = FIELD_START;
                } else {
                    *write++ = c;
                    state = IN_FIELD;
                }
                break;
        }
    }

    if (state == IN_QUOTED) {
        csv_set_error(r->error, CSV_ERR_LEN, "unterminated quoted field");
        return -1;
    }

    *write = '\0';
    return 0;
}