/* Minimal self-contained tests (no framework). Exit code 0 = all passed. */
#include "csv.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TMP "csv_test_tmp.csv"

static int failures = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);         \
            failures++;                                                      \
        }                                                                    \
    } while (0)

static void write_raw(const char *data, size_t len) {
    FILE *f = fopen(TMP, "wb");
    if (!f) { perror("fopen"); exit(2); }
    fwrite(data, 1, len, f);
    fclose(f);
}

/* Read the next row and compare it with `n` expected fields. */
static int expect_row(CsvReader *r, size_t n, const char **want) {
    char **row = csv_reader_next(r);
    if (!row) return 0;
    if (csv_reader_field_count(r) != n) return 0;
    for (size_t i = 0; i < n; i++)
        if (strcmp(row[i], want[i]) != 0) return 0;
    return 1;
}

static void expect_end(CsvReader *r) {
    CHECK(csv_reader_next(r) == NULL);
    CHECK(csv_reader_error(r)[0] == '\0');
}

static void test_basic(void) {
    printf("basic rows, empty fields, no trailing newline\n");
    write_raw("a,b,c\n1,,3\nx,y,z", 16);
    CsvReader *r = csv_reader_open(TMP, ',');
    CHECK(r != NULL);
    const char *r1[] = {"a","b","c"}, *r2[] = {"1","","3"}, *r3[] = {"x","y","z"};
    CHECK(expect_row(r, 3, r1));
    CHECK(expect_row(r, 3, r2));
    CHECK(expect_row(r, 3, r3));
    expect_end(r);
    csv_reader_close(r);
}

static void test_line_endings(void) {
    printf("CRLF and lone CR line endings\n");
    const char *d = "a,b\r\nc,d\re,f\r\n";
    write_raw(d, strlen(d));
    CsvReader *r = csv_reader_open(TMP, ',');
    const char *r1[] = {"a","b"}, *r2[] = {"c","d"}, *r3[] = {"e","f"};
    CHECK(expect_row(r, 2, r1));
    CHECK(expect_row(r, 2, r2));
    CHECK(expect_row(r, 2, r3));
    expect_end(r);
    csv_reader_close(r);
}

static void test_quoting(void) {
    printf("quoted fields: delimiter, escaped quote, embedded newline\n");
    const char *d = "\"a,b\",\"say \"\"hi\"\"\",\"line1\nline2\",\"cr\r\nlf\"\n";
    write_raw(d, strlen(d));
    CsvReader *r = csv_reader_open(TMP, ',');
    const char *w[] = {"a,b", "say \"hi\"", "line1\nline2", "cr\r\nlf"};
    CHECK(expect_row(r, 4, w));
    expect_end(r);
    csv_reader_close(r);
}

static void test_blank_lines(void) {
    printf("blank lines are skipped, not treated as end of file\n");
    const char *d = "a,b\n\nc,d\n\n\ne,f\n";
    write_raw(d, strlen(d));
    CsvReader *r = csv_reader_open(TMP, ',');
    const char *r1[] = {"a","b"}, *r2[] = {"c","d"}, *r3[] = {"e","f"};
    CHECK(expect_row(r, 2, r1));
    CHECK(expect_row(r, 2, r2));
    CHECK(expect_row(r, 2, r3));
    expect_end(r);
    csv_reader_close(r);
}

static void test_stray_quote(void) {
    printf("a quote inside an unquoted field does not swallow later rows\n");
    const char *d = "5\" pipe,x\nnext,row\n";
    write_raw(d, strlen(d));
    CsvReader *r = csv_reader_open(TMP, ',');
    const char *r1[] = {"5\" pipe","x"}, *r2[] = {"next","row"};
    CHECK(expect_row(r, 2, r1));
    CHECK(expect_row(r, 2, r2));
    expect_end(r);
    csv_reader_close(r);
}

static void test_unterminated(void) {
    printf("unterminated quoted field reports an error\n");
    const char *d = "a,\"never closed\nb,c\n";
    write_raw(d, strlen(d));
    CsvReader *r = csv_reader_open(TMP, ',');
    CHECK(csv_reader_next(r) == NULL);
    CHECK(strstr(csv_reader_error(r), "unterminated") != NULL);
    csv_reader_close(r);
}

static void test_custom_delimiter(void) {
    printf("custom delimiter\n");
    const char *d = "a;b,c;\"d;e\"\n";
    write_raw(d, strlen(d));
    CsvReader *r = csv_reader_open(TMP, ';');
    const char *w[] = {"a", "b,c", "d;e"};
    CHECK(expect_row(r, 3, w));
    expect_end(r);
    csv_reader_close(r);
}

static void test_big_row(void) {
    printf("rows longer than the initial buffers (long line, many fields)\n");
    enum { NFIELDS = 1000, FLEN = 50 };
    size_t cap = (size_t)NFIELDS * (FLEN + 1) + 2;
    char *buf = malloc(cap);
    size_t len = 0;
    for (int i = 0; i < NFIELDS; i++) {
        if (i) buf[len++] = ',';
        memset(buf + len, 'a' + (i % 26), FLEN);
        len += FLEN;
    }
    buf[len++] = '\n';
    write_raw(buf, len);
    CsvReader *r = csv_reader_open(TMP, ',');
    char **row = csv_reader_next(r);
    CHECK(row != NULL);
    CHECK(csv_reader_field_count(r) == NFIELDS);
    if (row && csv_reader_field_count(r) == NFIELDS) {
        CHECK(strlen(row[0]) == FLEN && row[0][0] == 'a');
        CHECK(strlen(row[NFIELDS - 1]) == FLEN);
    }
    expect_end(r);
    csv_reader_close(r);
    free(buf);
}

static void test_writer_roundtrip(void) {
    printf("writer output is read back unchanged\n");
    const char *row1[] = {"plain", "with,comma", "with \"quote\"", "two\nlines", ""};
    const char *row2[] = {"", "", "", "", "end"};

    CsvWriter *w = csv_writer_open(TMP, ',', 0);
    CHECK(w != NULL);
    CHECK(csv_writer_write_row(w, row1, 5) == 0);
    CHECK(csv_writer_write_row(w, row2, 5) == 0);
    CHECK(csv_writer_write_field(w, "x") == 0);
    CHECK(csv_writer_write_field(w, NULL) == 0);
    CHECK(csv_writer_write_field(w, "z") == 0);
    CHECK(csv_writer_end_row(w) == 0);
    csv_writer_close(w);

    CsvReader *r = csv_reader_open(TMP, ',');
    const char *row3[] = {"x", "", "z"};
    CHECK(expect_row(r, 5, row1));
    CHECK(expect_row(r, 5, row2));
    CHECK(expect_row(r, 3, row3));
    expect_end(r);
    csv_reader_close(r);
}

static void test_writer_format(void) {
    printf("writer: exact output, quote_all, custom delimiter\n");
    char buf[256];
    const char *row[] = {"a", "b,c", "d\"e"};

    CsvWriter *w = csv_writer_open(TMP, ',', 0);
    csv_writer_write_row(w, row, 3);
    csv_writer_close(w);
    FILE *f = fopen(TMP, "rb");
    size_t n = fread(buf, 1, sizeof buf - 1, f); buf[n] = '\0'; fclose(f);
    CHECK(strcmp(buf, "a,\"b,c\",\"d\"\"e\"\n") == 0);

    w = csv_writer_open(TMP, ';', 1);
    csv_writer_write_row(w, row, 3);
    csv_writer_close(w);
    f = fopen(TMP, "rb");
    n = fread(buf, 1, sizeof buf - 1, f); buf[n] = '\0'; fclose(f);
    CHECK(strcmp(buf, "\"a\";\"b,c\";\"d\"\"e\"\n") == 0);
}

static void test_open_failures(void) {
    printf("open failures and invalid arguments\n");
    CHECK(csv_reader_open(NULL, ',') == NULL);
    CHECK(csv_reader_open("/no/such/dir/no_such_file.csv", ',') == NULL);
    CHECK(csv_writer_open(NULL, ',', 0) == NULL);
    CHECK(csv_writer_open("/no/such/dir/out.csv", ',', 0) == NULL);

    write_raw("a\n", 2);
    CHECK(csv_reader_open(TMP, '"') == NULL);
    CHECK(csv_reader_open(TMP, '\n') == NULL);
    CHECK(csv_reader_open(TMP, '\r') == NULL);
    CHECK(csv_reader_open(TMP, '\0') == NULL);
    CHECK(csv_writer_open(TMP, '"', 0) == NULL);

    /* NULL handles must be safe */
    csv_reader_close(NULL);
    csv_writer_close(NULL);
    CHECK(csv_reader_next(NULL) == NULL);
    CHECK(csv_reader_field_count(NULL) == 0);
    CHECK(csv_reader_error(NULL)[0] == '\0');
}

static void test_embedded_nul(void) {
    printf("embedded NUL byte is an error, not a silently cut row\n");

    /* NUL in the middle of an unquoted row; the first row is fine. */
    write_raw("a,b\nc,d\0e,f\ng,h\n", 16);
    CsvReader *r = csv_reader_open(TMP, ',');
    CHECK(r != NULL);
    const char *r1[] = {"a", "b"};
    CHECK(expect_row(r, 2, r1));
    CHECK(csv_reader_next(r) == NULL);
    CHECK(strstr(csv_reader_error(r), "NUL") != NULL);
    /* The stream is now in the middle of a row, so the reader stops and the
     * error stays visible instead of returning a garbage row. */
    CHECK(csv_reader_next(r) == NULL);
    CHECK(strstr(csv_reader_error(r), "NUL") != NULL);
    csv_reader_close(r);

    /* NUL inside a quoted field. */
    write_raw("\"a\0b\",c\n", 8);
    r = csv_reader_open(TMP, ',');
    CHECK(r != NULL);
    CHECK(csv_reader_next(r) == NULL);
    CHECK(strstr(csv_reader_error(r), "NUL") != NULL);
    csv_reader_close(r);
}

static void test_empty_file(void) {
    printf("empty file\n");
    write_raw("", 0);
    CsvReader *r = csv_reader_open(TMP, ',');
    CHECK(r != NULL);
    expect_end(r);
    csv_reader_close(r);
}

int main(void) {
    test_basic();
    test_line_endings();
    test_quoting();
    test_blank_lines();
    test_stray_quote();
    test_unterminated();
    test_custom_delimiter();
    test_big_row();
    test_writer_roundtrip();
    test_writer_format();
    test_open_failures();
    test_empty_file();
    test_embedded_nul();

    remove(TMP);
    if (failures) {
        printf("\n%d check(s) FAILED\n", failures);
        return 1;
    }
    printf("\nall tests passed\n");
    return 0;
}
