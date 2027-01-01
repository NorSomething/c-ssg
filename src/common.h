#ifndef COMMON_H
#define COMMON_H

#include <stdlib.h>

struct each_file {
    char* name;
    char** lines;
    int line_count;
    int head_dir_md;
};

struct metadata {
    char key[32];
    char value[4096];
};

struct frontmatter {
    struct metadata entries[32];

    int count;
};

struct each_file get_struct(char* list_of_markdown_names);
int has_markdown_extension(const char* filename);

struct frontmatter *get_filled_metadata();

char* parse_line(char** line, int n);
char* parse_buttons(char* line, char* url, char* text);

void append_escaped_text(char* out, size_t n, size_t* used, const char* text);
char** file_reader(char* filename, int* line_count);

/* Test functions */
int test_parse_line_basic();
int test_parse_line_multiple();
int test_parse_line_empty();
int test_parse_line_no_colon();
int test_parse_buttons_basic();
int test_parse_buttons_special_chars();
int test_parse_buttons_no_text();
int test_frontmatter_basic();
int test_frontmatter_multiple_entries();
int test_frontmatter_invalid_key();
int test_escape_text_unescaped();
int test_escape_text_escaped();
int test_escape_text_special_chars();
int test_reader_basic();
int test_has_markdown_extension_valid();
int test_has_markdown_extension_empty_short();
int test_has_markdown_extension_null();
int test_has_markdown_extension_wrong_suffix();
int test_has_markdown_extension_uppercase();
int test_has_markdown_extension_not_at_end();
int test_reader_multiple_lines();
int test_reader_nonexistent_file();
int test_reader_empty_file();

#endif
