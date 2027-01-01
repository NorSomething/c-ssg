/* Test escaped text function */
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include "common.h"

int test_escape_text_unescaped() {
    char *out = malloc(128);
    size_t used = 0;
    const char *text = "Hello World";
    size_t n = 32;

    append_escaped_text(out, n, &used, text);

    if (strcmp(out, "Hello World") != 0) {
        printf("  Expected: Hello World, Got: %s\n", out);
        free(out);
        return 1;
    }

    free(out);
    return 0;
}

int test_escape_text_escaped() {
    char *out = malloc(128);
    size_t used = 0;
    const char *text = "A &amp; B";
    size_t n = 32;

    append_escaped_text(out, n, &used, text);

    if (strcmp(out, "A &amp; B") != 0) {
        printf("  Expected: A &amp; B, Got: %s\n", out);
        free(out);
        return 1;
    }

    free(out);
    return 0;
}

int test_escape_text_special_chars() {
    char *out = malloc(128);
    size_t used = 0;
    const char *text = "<script>alert('xss')</script>";
    size_t n = 128;

    append_escaped_text(out, n, &used, text);

    if (strcmp(out, "&lt;script&gt;alert(&#39;xss&#39;)&lt;/script&gt;") != 0) {
        printf("  Expected: escaped, Got: %s\n", out);
        free(out);
        return 1;
    }

    free(out);
    return 0;
}

/* Test file reader */
int test_reader_basic() {
    char **lines = malloc(128);
    int line_count;

    if (lines == NULL) {
        printf("  malloc failed\n");
        return 1;
    }

    lines = file_reader("src/tests.c", &line_count);

    if (lines == NULL) {
        printf("  Expected: non-NULL, Got: NULL\n");
        free(lines);
        return 1;
    }

    if (line_count <= 0) {
        printf("  Expected: line_count > 0, Got: %d\n", line_count);
        free(lines);
        return 1;
    }

    for (int i = 0; i < line_count; i++) {
        free(lines[i]);
    }
    free(lines);
    return 0;
}

int test_reader_multiple_lines() {
    char **lines = malloc(1024);
    int line_count;

    if (lines == NULL) {
        return 1;
    }

    lines = file_reader("src/tests.c", &line_count);

    if (lines == NULL) {
        printf("  Expected: non-NULL\n");
        free(lines);
        return 1;
    }

    if (line_count <= 0) {
        printf("  Expected: line_count > 0\n");
        free(lines);
        return 1;
    }

    if (line_count > 10) {
        printf("  Expected: line_count <= 10, Got: %d\n", line_count);
        for (int i = 0; i < line_count; i++) {
            free(lines[i]);
        }
        free(lines);
        return 1;
    }

    for (int i = 0; i < line_count; i++) {
        free(lines[i]);
    }
    free(lines);
    return 0;
}

int test_reader_nonexistent_file() {
    char **lines = malloc(128);
    int line_count;

    lines = file_reader("src/nonexistent.c", &line_count);

    if (lines != NULL) {
        printf("  Expected: NULL for nonexistent file\n");
        for (int i = 0; i < line_count; i++) {
            free(lines[i]);
        }
        free(lines);
        return 1;
    }

    return 0;
}

int test_reader_empty_file() {
    char **lines = malloc(128);
    int line_count;

    lines = file_reader("src/nonexistent.c", &line_count);

    if (lines != NULL) {
        printf("  Expected: NULL\n");
        for (int i = 0; i < line_count; i++) {
            free(lines[i]);
        }
        free(lines);
        return 1;
    }

    return 0;
}

/* Test has_markdown_extension function */
int test_has_markdown_extension_valid() {
    if (!has_markdown_extension("test.md")) {
        printf("  Expected: true, Got: false\n");
        return 1;
    }
    if (!has_markdown_extension("file.md")) {
        printf("  Expected: true, Got: false\n");
        return 1;
    }
    if (!has_markdown_extension("docs/readme.md")) {
        printf("  Expected: true, Got: false\n");
        return 1;
    }
    return 0;
}

int test_has_markdown_extension_empty_short() {
    if (has_markdown_extension("")) {
        printf("  Expected: false for empty string, Got: true\n");
        return 1;
    }
    if (has_markdown_extension("m")) {
        printf("  Expected: false for short string, Got: true\n");
        return 1;
    }
    if (has_markdown_extension("md")) {
        printf("  Expected: false for short string, Got: true\n");
        return 1;
    }
    return 0;
}

int test_has_markdown_extension_null() {
    if (has_markdown_extension(NULL) != 0) {
        printf("  Expected: 0 for NULL, Got: %d\n", has_markdown_extension(NULL));
        return 1;
    }
    return 0;
}

int test_has_markdown_extension_wrong_suffix() {
    if (has_markdown_extension("test.txt")) {
        printf("  Expected: false for .txt, Got: true\n");
        return 1;
    }
    if (has_markdown_extension("test.html")) {
        printf("  Expected: false for .html, Got: true\n");
        return 1;
    }
    if (has_markdown_extension("test.pdf")) {
        printf("  Expected: false for .pdf, Got: true\n");
        return 1;
    }
    return 0;
}

int test_has_markdown_extension_uppercase() {
    if (has_markdown_extension(".MD")) {
        printf("  Expected: false for .MD, Got: true\n");
        return 1;
    }
    if (has_markdown_extension("file.MD")) {
        printf("  Expected: false for .MD, Got: true\n");
        return 1;
    }
    return 0;
}

int test_has_markdown_extension_not_at_end() {
    if (has_markdown_extension("file.md.md")) {
        printf("  Expected: false for .md.md, Got: true\n");
        return 1;
    }
    if (has_markdown_extension("file.md.backup")) {
        printf("  Expected: false for .md.backup, Got: true\n");
        return 1;
    }
    if (has_markdown_extension("amdm")) {
        printf("  Expected: false for amdm, Got: true\n");
        return 1;
    }
    return 0;
}

/* Main test runner */
int main() {
    int failures = 0;

    printf("=== c-ssg Test Suite ===\n\n");

    failures += test_parse_line_basic();
    failures += test_parse_line_multiple();
    failures += test_parse_line_empty();
    failures += test_parse_line_no_colon();
    failures += test_parse_buttons_basic();
    failures += test_parse_buttons_special_chars();
    failures += test_parse_buttons_no_text();

    failures += test_frontmatter_basic();
    failures += test_frontmatter_multiple_entries();
    failures += test_frontmatter_invalid_key();

    failures += test_escape_text_unescaped();
    failures += test_escape_text_escaped();
    failures += test_escape_text_special_chars();

    failures += test_reader_basic();
    failures += test_reader_multiple_lines();
    failures += test_reader_nonexistent_file();
    failures += test_reader_empty_file();

    failures += test_has_markdown_extension_valid();
    failures += test_has_markdown_extension_empty_short();
    failures += test_has_markdown_extension_null();
    failures += test_has_markdown_extension_wrong_suffix();
    failures += test_has_markdown_extension_uppercase();
    failures += test_has_markdown_extension_not_at_end();

    printf("\n=== Results ===\n");
    printf("Total failures: %d\n", failures);

    return failures;
}
