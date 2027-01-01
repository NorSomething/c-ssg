#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>

#include "common.h"

#define HTML_BOILERPLATE \
"<!DOCTYPE html>\n" \
"<html lang=\"en\">\n" \
"<head>\n" \
"    <meta charset=\"UTF-8\">\n" \
"    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n" \
"    <title>Document</title>\n" \
"    <link rel=\"stylesheet\" href=\"cssfiles/styles.css\">\n" \
"</head>\n" \
"<body>\n" \
"\n" \

/*
 * below is some javascript fuckery to get current tab in the navbar to highlight it
 * i have no idea how it works
 */

//global navbar on every page
char navbar_html[8192] = "<nav class=\"navbar\">\n<button id=\"theme-toggle\">Theme Switcher</button>\n";
const char *updated_at = "Unknown";

static int append_text(char *dst, size_t capacity, const char *src) {
    size_t used = strlen(dst);
    size_t extra = strlen(src);
    if (used >= capacity || extra >= capacity - used) return 0;
    memcpy(dst + used, src, extra + 1);
    return 1;
}

const char* get_meta(const struct frontmatter* fm, const char* key) {
    for (int i = 0; i < fm->count; i++) {
        if (strcmp(fm->entries[i].key, key) == 0) {
            return fm->entries[i].value;
        }
    }
    return NULL;
}

void add_top_of_html(const char* title, const char* topbar_position, FILE* fp) {

    char temp[1024];
    snprintf(temp, sizeof(temp), "<!DOCTYPE html>\n" \
    "<html lang=\"en\">\n" \
    "<head>\n" \
    "    <meta charset=\"UTF-8\">\n" \
    "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n" \
    "    <title>%s</title>\n" \
    "    <link rel=\"stylesheet\" href=\"cssfiles/styles.css\">\n" \
    "</head>\n" \
    "<body class=\"topbar-%s\">\n" \
    "\n", title, topbar_position);

    fputs(temp, fp);

}

void add_bottom_of_html(const struct frontmatter* fm, FILE* fp) {
    fputs("</div>\n", fp);
    const char *footer_imgs = get_meta(fm, "footer_imgs");

    if (footer_imgs != NULL && *footer_imgs != '\0') {
        fputs("<div class=\"footer-imgs\" aria-label=\"Footer images\">\n", fp);
        const char *item = footer_imgs;

        while (*item) {

            while (*item == ',' || *item == ' ' || *item == '\t')
                item++;
            if (!*item)
                break;

            const char *end = strchr(item, ',');
            size_t len;
            if (end != NULL)
                len = (size_t)(end - item);
            else
                len = strlen(item);

            while (len > 0 && (item[len - 1] == ' ' || item[len - 1] == '\t'))
                len--;

            if (len > 0) {
                fprintf(fp, "    <img src=\"%.*s\" alt=\"\" width=\"88\" height=\"31\" loading=\"lazy\">\n", (int)len, item);
            }

            if (!end)
                break;

            item = end + 1;
        }
        fputs("</div>\n", fp);
    }
    fputs("<footer class=\"site-footer\">\n"
    "    <span class=\"footer-credit\">made with love using <a href=\"https://github.com/NorSomething/c-ssg\" target=\"_blank\">c-ssg</a> :)</span>\n",
    fp);

    fprintf(fp,
        "    <span class=\"footer-updated\">Last updated: %s</span>\n",
        updated_at);

    fputs("    <span class=\"footer-links\">\n", fp);

    for (int i = 0; i < fm->count; i++) {
        const char* key = fm->entries[i].key;
        const char* value = fm->entries[i].value;

        // thse keys describe the page itsel, like not not bottom bar
		if (strcmp(key, "title") == 0 || strcmp(key, "tag") == 0 || strcmp(key, "tags") == 0 || strcmp(key, "topbar") == 0 || strcmp(key, "footer_imgs") == 0) {
            continue;
        }

        fprintf(fp, "        <a href=\"%s\" target=\"_blank\">%s</a>\n", value, key);
    }

    fputs("    </span>\n"
"</footer>\n"
"</main>\n"
"<script>\n" \
"const savedTheme = localStorage.getItem('theme');\n" \
"if (savedTheme) {\n" \
"  document.documentElement.dataset.theme = savedTheme;\n" \
"}\n" \
"\n" \
"const button = document.getElementById('theme-toggle');\n" \
"if (button) button.onclick = () => {\n" \
"  const dark = document.documentElement.dataset.theme === 'dark';\n" \
"  document.documentElement.dataset.theme = dark ? 'light' : 'dark';\n" \
"  localStorage.setItem('theme', dark ? 'light' : 'dark');\n" \
"};\n" \
"\n" \
"const currentPath = window.location.pathname.split('/').pop();\n" \
"document.querySelectorAll('.navbar a').forEach(link => {\n" \
"  const linkPath = link.getAttribute('href');\n" \
"  if (linkPath === currentPath || link.href === window.location.href) {\n" \
"    link.classList.add('active');\n" \
"  }\n" \
"});\n" \
"</script>\n" \
"</body>\n" \
"</html>", fp);

}

static const char *get_topbar_position(const struct frontmatter *fm) {
    const char *position = get_meta(fm, "topbar");

    //funni long if cond lol
    if (position == NULL || strcmp(position, "top") == 0 || strcmp(position, "left") == 0 || strcmp(position, "right") == 0 || strcmp(position, "none") == 0) {
        return position == NULL ? "top" : position;
    }

    fprintf(stderr, "Warning: unknown topbar position '%s'; using top.\n", position);
    return "top";
}

void add_searchable_tags(FILE* fp) {
    fputs("<form id=\"tag-search-form\">\n"
          "  <input id=\"tag-search\" type=\"search\" placeholder=\"Search...\" aria-label=\"Search..\">\n"
          "</form>\n"
          "<script>\n"
          "document.addEventListener('DOMContentLoaded', () => {\n"
          "  const tagSearchForm = document.getElementById('tag-search-form');\n"
          "  const tagSearchInput = document.getElementById('tag-search');\n"
          "  const blogItems = document.querySelectorAll('.file-list > li');\n"
          "  function filterBlogsByTags() {\n"
          "    const terms = tagSearchInput.value.toLocaleLowerCase().split(',').map(term => term.trim()).filter(Boolean);\n"
          "    blogItems.forEach(item => {\n"
          "      const tags = Array.from(item.querySelectorAll('.tag')).map(tag => tag.textContent.toLocaleLowerCase());\n"
          "      item.hidden = !terms.every(term => tags.some(tag => tag.includes(term)));\n"
          "    });\n"
          "  }\n"
          "  tagSearchForm.addEventListener('submit', event => { event.preventDefault(); filterBlogsByTags(); });\n"
          "  tagSearchInput.addEventListener('input', filterBlogsByTags);\n"
          "});\n"
          "</script>\n", fp);
}

void print_all_tags(struct frontmatter* fm) {
    for (int i = 0; i < fm->count; i++) {
        if (strcmp(fm->entries[i].key, "tag") == 0 || strcmp(fm->entries[i].key, "tags") == 0) {
            printf("Found tag: %s\n", fm->entries[i].value);
        }
    }
}

void build_tags_html(struct frontmatter* fm, char* out, size_t out_size) {
    out[0] = '\0'; //lowk no idea why we need this.. </3
    int has_tags = 0;

    for (int i = 0; i < fm->count; i++) {
        if (strcmp(fm->entries[i].key, "tag") != 0) {
            continue;
        }
        if (!has_tags) {
            strncat(out, " <span class=\"tags\">", out_size - strlen(out) - 1);
            has_tags = 1;
        }
        char tag_span_html[512];
        snprintf(tag_span_html, sizeof(tag_span_html), "<span class=\"tag\">%s</span>", fm->entries[i].value);
        strncat(out, tag_span_html, out_size - strlen(out) - 1);
    }

    if (has_tags) {
        strncat(out, "</span>", out_size - strlen(out) - 1);
    }
}

void remove_md_extension(char* out, char* in, size_t out_size) {

    strncpy(out, in, out_size-1);
    out[out_size-1] = '\0';

    char* dot = strchr(out, '.');
    if (dot != NULL && strcmp(dot, ".md") == 0) {
        *dot = '\0';
    }

}

void make_html_page(char* output, char* body, int is_directory_page) {

    struct frontmatter *fm = get_filled_metadata();
    struct frontmatter empty_frontmatter = {0};
    const struct frontmatter *page_frontmatter = fm;
    const char* page_title = NULL;
    const char* topbar_position = "top";

    //dont let child's footer links leak into dir title tag
    if (is_directory_page) {
        page_title = output;
        page_frontmatter = &empty_frontmatter;
    } else {
        page_title = get_meta(fm, "title");
        topbar_position = get_topbar_position(fm);
    }

    if (page_title == NULL) {
        page_title = output;
    }

	// hmmm do i realllyyy need to add catches for when they dont put tags or will it be caught automatically by my perfect code

	char temp[256];
    snprintf(temp, sizeof(temp), "htmlfiles/%s.html", output);
    FILE *fp = fopen(temp, "w");
    if (fp == NULL) {
        perror("Error when makign html file..");
        exit(1);
    }

    add_top_of_html(page_title, topbar_position, fp);
    print_all_tags(fm);

    if (strcmp(topbar_position, "none") == 0) {
        fputs("<main class=\"page-main\">\n<div class=\"content-container\">\n", fp);
    }
    else {
        fputs(navbar_html, fp);
    }

    if (is_directory_page) {
        add_searchable_tags(fp);
    }

    fputs(body, fp);
	add_bottom_of_html(page_frontmatter, fp);
    fclose(fp);

}

void parse_markdown_to_html(char* path, char* output) {

    struct each_file file = get_struct(path);

    if (file.lines == NULL) {
        printf("Read error in %s, skipping...\n", path);
        return;
    }

    char *parsed_line = parse_line(file.lines, file.line_count);
    if (parsed_line == NULL) {
        fprintf(stderr, "Markdown input in %s is too large to render; skipping it.\n", path);
        for (int j = 0; j < file.line_count; j++) free(file.lines[j]);
        free(file.lines);
        return;
    }

    make_html_page(output, parsed_line, 0); //normal md file
    //cleanup
    free(parsed_line);
    for (int j = 0; j < file.line_count; j++) {
        free(file.lines[j]);
    }
    free(file.lines);

}

int main(int argc, char* argv[]) {

    for (int i = 1; i < argc; i++) {
            if (strcmp(argv[i], "--updated-at") == 0 && i + 1 < argc) {
                updated_at = argv[++i];
            }
        }

    char list_of_markdown_names[127][128];
    int markdown_names_index = 0;

    char list_of_folder_names[32][64];
    int folder_name_index = 0;

    struct dirent *de; //dirent entry
    DIR *dir_stream = opendir("markdowns");
    if (dir_stream == NULL) {
        perror("Error while opening the markdown directory");
        exit(1);
    }

    while(((de = readdir(dir_stream)) != NULL)) {

        if ((strcmp(de->d_name, ".") == 0) || (strcmp(de->d_name, "..") == 0)) {
            continue;
        }

        //if subfolder remember it
        char full_path[512];
        snprintf(full_path, sizeof(full_path), "markdowns/%s", de->d_name);

        struct stat st;
        if (stat(full_path, &st) == 0 && S_ISDIR(st.st_mode)) {
            if (strlen(de->d_name) >= sizeof(list_of_folder_names[0])) {
                fprintf(stderr, "Warning: folder name is too long; skipping %s\n", de->d_name);
                continue;
            }
            if (folder_name_index >= (int)(sizeof(list_of_folder_names) / sizeof(list_of_folder_names[0]))) {
                fprintf(stderr, "Warning: too many markdown folders; skipping %s\n", de->d_name);
                continue;
            }
            memcpy(list_of_folder_names[folder_name_index], de->d_name, strlen(de->d_name) + 1);
            folder_name_index++;
            continue;
        }

        size_t len = strlen(de->d_name);

        if (!has_markdown_extension(de->d_name)) {
            continue;
        }

        if (len >= sizeof(list_of_markdown_names[0])) {
            fprintf(stderr, "Warning: markdown filename is too long; skipping %s\n", de->d_name);
            continue;
        }

        if (markdown_names_index >= (int)(sizeof(list_of_markdown_names) / sizeof(list_of_markdown_names[0]))) {
            fprintf(stderr, "Warning: too many markdown files; skipping %s\n", de->d_name);
            continue;
        }
        memcpy(list_of_markdown_names[markdown_names_index], de->d_name, len + 1);

        markdown_names_index++;

    }

    closedir(dir_stream);

    //building the nav bar
    for (int i = 0; i < markdown_names_index; i++) {

        char link_name[128];
        remove_md_extension(link_name, list_of_markdown_names[i], sizeof(link_name));

        char link_buffer[288];
        snprintf(link_buffer, sizeof(link_buffer), "    <a href=\"%s.html\">%s</a>\n", link_name, link_name);
        if (!append_text(navbar_html, sizeof(navbar_html), link_buffer)) {
            fprintf(stderr, "Warning: navigation bar is full; remaining entries are omitted.\n");
            break;
        }

    }

        //one navbar entry per subfolder
        for (int i = 0; i < folder_name_index; i++) {

            char link_buffer[256];
            snprintf(link_buffer, sizeof(link_buffer), "    <a href=\"%s.html\">%s</a>\n", list_of_folder_names[i], list_of_folder_names[i]);
            if (!append_text(navbar_html, sizeof(navbar_html), link_buffer)) {
                fprintf(stderr, "Warning: navigation bar is full; remaining entries are omitted.\n");
                break;
            }

        }


    //all the stuff of the .md will be in this div
    append_text(navbar_html, sizeof(navbar_html), "</nav>\n<main class=\"page-main\">\n<div class=\"content-container\">\n");

    printf("Found %d markdown files. \n", markdown_names_index);

    //rendering non directory md files
    for (int i = 0; i < markdown_names_index; i++) {
        char output_name[128];
        remove_md_extension(output_name, list_of_markdown_names[i], sizeof(output_name));
        parse_markdown_to_html(list_of_markdown_names[i], output_name);
    }

    //rendering md files inside a directory
    for (int i = 0; i < folder_name_index; i++) {

        char folder_path[256];
        snprintf(folder_path, sizeof(folder_path), "markdowns/%s", list_of_folder_names[i]);

        DIR* folder_stream = opendir(folder_path);
        if (folder_stream == NULL) {
            printf("Error when opening folder : %s... skippinh\n", list_of_folder_names[i]);
            continue;
        }

        char file_list_html[4096] = "";

        char heading[256];
        snprintf(heading, sizeof(heading), "<h1>%s</h1>\n<ol class=\"file-list\">\n", list_of_folder_names[i]);
        append_text(file_list_html, sizeof(file_list_html), heading);

        struct dirent *fde; //file directory entry

        while((fde = readdir(folder_stream)) != NULL) {

            if ((strcmp(fde->d_name, ".") == 0) ||  (strcmp(fde->d_name, "..") == 0)) {
                continue;
            }

            //same getting md file logic from dir as above
            if (!has_markdown_extension(fde->d_name)) {
                continue;
            }

            char link_name[128];
            remove_md_extension(link_name, fde->d_name, sizeof(link_name));

            char name_of_html[256];
            snprintf(name_of_html, sizeof(name_of_html), "%s__%s", list_of_folder_names[i], link_name);

            char sub_path[512];
            snprintf(sub_path, sizeof(sub_path), "%s/%s", list_of_folder_names[i], fde->d_name);

            parse_markdown_to_html(sub_path, name_of_html); //first this to get filed metadata for tags

            char tags_html[512];
            build_tags_html(get_filled_metadata(), tags_html, sizeof(tags_html));

            char dir_list_buffer[1024];
            snprintf(dir_list_buffer, sizeof(dir_list_buffer), "<li><a href=\"%s.html\">%s%s</a></li>\n", name_of_html, link_name, tags_html);
            if (!append_text(file_list_html, sizeof(file_list_html), dir_list_buffer)) {
                fprintf(stderr, "Warning: listing for %s is full; remaining entries are omitted.\n", list_of_folder_names[i]);
                break;
            }

        }

        closedir(folder_stream);
        append_text(file_list_html, sizeof(file_list_html), "</ol>\n");

        make_html_page(list_of_folder_names[i], file_list_html, 1); //dir heading name md file

    }

    return 0;

}
