/* Write a small CSV file, then read it back.
 *
 *   ./csv_example [path]      (default path: example.csv)
 */
#include "csv.h"

#include <stdio.h>

int main(int argc, char **argv) {
    const char *path = (argc > 1) ? argv[1] : "example.csv";

    /* ---- write ---- */
    CsvWriter *w = csv_writer_open(path, ',', 0);
    if (!w) {
        fprintf(stderr, "cannot open '%s' for writing\n", path);
        return 1;
    }

    const char *header[] = { "name", "city", "note" };
    const char *alice[]  = { "Alice", "Paris", "likes \"quotes\", commas" };
    const char *bob[]    = { "Bob",   "Tehran", "two\nlines" };

    int rc = 0;
    rc |= csv_writer_write_row(w, header, 3);
    rc |= csv_writer_write_row(w, alice, 3);
    rc |= csv_writer_write_row(w, bob, 3);

    /* Field-by-field API */
    rc |= csv_writer_write_field(w, "Carol");
    rc |= csv_writer_write_field(w, "Berlin");
    rc |= csv_writer_write_field(w, "");
    rc |= csv_writer_end_row(w);

    if (rc != 0) {
        fprintf(stderr, "write failed: %s\n", csv_writer_error(w));
        csv_writer_close(w);
        return 1;
    }
    csv_writer_close(w);

    /* ---- read ---- */
    CsvReader *r = csv_reader_open(path, ',');
    if (!r) {
        fprintf(stderr, "cannot open '%s' for reading\n", path);
        return 1;
    }

    char **row;
    int line = 0;
    while ((row = csv_reader_next(r)) != NULL) {
        size_t n = csv_reader_field_count(r);
        printf("row %d (%zu fields):", ++line, n);
        for (size_t i = 0; i < n; i++) {
            printf(" [%s]", row[i]);
        }
        printf("\n");
    }

    /* NULL means end of file *or* an error -- the error string tells which. */
    if (csv_reader_error(r)[0] != '\0') {
        fprintf(stderr, "read failed: %s\n", csv_reader_error(r));
        csv_reader_close(r);
        return 1;
    }

    csv_reader_close(r);
    return 0;
}
