/* Simple Line Editor - Puneeth Kumar V
 * C11; an array of owned strings; 1-based user line numbers.
 */
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINES 1000
#define MAX_TEXT 1000
#define MAX_COMMAND (MAX_TEXT + 64)

typedef struct {
    char *lines[MAX_LINES];
    size_t count;
} Document;

/* Return 1 for a line, 0 for EOF, -1 for overlong input, -2 for I/O error.
 * Consume the whole line even when it exceeds the buffer.
 */
static int read_line(FILE *stream, char *buffer, size_t limit) {
    size_t length = 0;
    int ch, too_long = 0;
    while ((ch = fgetc(stream)) != EOF && ch != '\n') {
        if (length < limit) buffer[length++] = (char)ch;
        else too_long = 1;
    }
    buffer[length] = '\0';
    if (ferror(stream)) return -2;
    if (too_long) return -1;
    if (ch == EOF && length == 0) return 0;
    if (length && buffer[length - 1] == '\r') buffer[length - 1] = '\0';
    return 1;
}

static void clear_document(Document *doc) {
    for (size_t i = 0; i < doc->count; ++i) free(doc->lines[i]);
    doc->count = 0;
}

static int insert_line(Document *doc, size_t position, const char *text) {
    if (position < 1 || position > doc->count + 1) {
        puts("Error: insert position must be between 1 and line count + 1.");
        return 0;
    }
    if (doc->count == MAX_LINES || strlen(text) > MAX_TEXT) {
        puts("Error: document or line capacity exceeded.");
        return 0;
    }
    char *copy = malloc(strlen(text) + 1);
    if (!copy) { puts("Error: out of memory."); return 0; }
    strcpy(copy, text);
    for (size_t i = doc->count; i > position - 1; --i)
        doc->lines[i] = doc->lines[i - 1];
    doc->lines[position - 1] = copy;
    ++doc->count;
    return 1;
}

static void delete_line(Document *doc, size_t position) {
    if (position < 1 || position > doc->count) {
        puts("Error: no line at that position.");
        return;
    }
    free(doc->lines[position - 1]);
    for (size_t i = position; i < doc->count; ++i)
        doc->lines[i - 1] = doc->lines[i];
    --doc->count;
    printf("Deleted line %zu.\n", position);
}

static void display_document(const Document *doc) {
    if (!doc->count) puts("(empty document)");
    for (size_t i = 0; i < doc->count; ++i)
        printf("%zu: %s\n", i + 1, doc->lines[i]);
}

static int load_document(Document *doc, const char *path) {
    FILE *file = fopen(path, "r");
    if (!file) { perror("Open failed"); return 0; }
    Document loaded = {0};
    char buffer[MAX_TEXT + 1];
    int status;
    while ((status = read_line(file, buffer, MAX_TEXT)) == 1) {
        if (!insert_line(&loaded, loaded.count + 1, buffer)) {
            clear_document(&loaded);
            fclose(file);
            return 0;
        }
    }
    int close_status = fclose(file);
    if (status < 0 || close_status != 0) {
        puts("Error: file read failed or a line exceeded 1000 characters; document unchanged.");
        clear_document(&loaded);
        return 0;
    }
    clear_document(doc);
    *doc = loaded;
    printf("Loaded %zu lines from %s.\n", doc->count, path);
    return 1;
}

static void save_document(const Document *doc, const char *path) {
    FILE *file = fopen(path, "w");
    if (!file) { perror("Save failed"); return; }
    int failed = 0;
    for (size_t i = 0; i < doc->count; ++i) {
        if (fprintf(file, "%s\n", doc->lines[i]) < 0) { failed = 1; break; }
    }
    if (fclose(file) != 0) failed = 1;
    if (failed) puts("Error: save incomplete; check the destination file.");
    else printf("Saved %zu lines to %s.\n", doc->count, path);
}

static void find_text(const Document *doc, const char *needle) {
    size_t matches = 0;
    for (size_t i = 0; i < doc->count; ++i) {
        if (strstr(doc->lines[i], needle)) {
            printf("%zu: %s\n", i + 1, doc->lines[i]);
            ++matches;
        }
    }
    printf("Matching lines: %zu\n", matches);
}

static void print_count(const Document *doc) {
    size_t words = 0;
    for (size_t i = 0; i < doc->count; ++i) {
        int inside_word = 0;
        for (const unsigned char *s = (const unsigned char *)doc->lines[i]; *s; ++s) {
            if (isspace(*s)) inside_word = 0;
            else if (!inside_word) { ++words; inside_word = 1; }
        }
    }
    printf("Lines: %zu | Words: %zu\n", doc->count, words);
}

static void print_help(void) {
    puts("i N TEXT  insert before line N (N=count+1 appends)");
    puts("d N       delete line N");
    puts("p         print all numbered lines");
    puts("w PATH    save to a text file (overwrites it)");
    puts("o PATH    open a text file (replaces current document)");
    puts("f TEXT    case-sensitive substring search");
    puts("c         line and whitespace-separated word count");
    puts("h         show help");
    puts("q         quit (save with w first)");
}

int main(int argc, char **argv) {
    Document doc = {0};
    char command[MAX_COMMAND + 1];
    if (argc > 2) { fprintf(stderr, "Usage: %s [text-file]\n", argv[0]); return 1; }
    puts("Simple Line Editor - Puneeth Kumar V");
    if (argc == 2 && !load_document(&doc, argv[1])) return 1;
    puts("Type h for help. Save with w before quitting.");
    for (;;) {
        printf("editor> ");
        fflush(stdout);
        int status = read_line(stdin, command, MAX_COMMAND);
        if (status == 0) break;
        if (status < 0) {
            puts("Error: input too long or input stream failed.");
            if (status == -2) break;
            continue;
        }
        char *start = command;
        while (isspace((unsigned char)*start)) ++start;
        if (!*start) continue;
        char action = *start++;
        if (*start && !isspace((unsigned char)*start)) {
            puts("Error: commands are single letters. Type h for help."); continue;
        }
        while (isspace((unsigned char)*start)) ++start;
        if (action == 'i' || action == 'd') {
            errno = 0;
            char *end;
            long number = strtol(start, &end, 10);
            if (end == start || errno == ERANGE || number < 1 || number > MAX_LINES + 1 ||
                (*end && !isspace((unsigned char)*end))) {
                puts("Error: expected a valid positive line number."); continue;
            }
            if (action == 'i') {
                const char *text = *end ? end + 1 : end;
                if (insert_line(&doc, (size_t)number, text)) printf("Inserted line %ld.\n", number);
            } else {
                while (isspace((unsigned char)*end)) ++end;
                if (*end) puts("Error: delete accepts only a line number.");
                else delete_line(&doc, (size_t)number);
            }
        } else if (action == 'w' || action == 'o' || action == 'f') {
            if (!*start) { puts("Error: missing path or search text."); continue; }
            if (action == 'w') save_document(&doc, start);
            else if (action == 'o') load_document(&doc, start);
            else find_text(&doc, start);
        } else {
            if (*start) { puts("Error: this command takes no arguments."); continue; }
            if (action == 'p') display_document(&doc);
            else if (action == 'c') print_count(&doc);
            else if (action == 'h') print_help();
            else if (action == 'q') break;
            else puts("Error: unknown command. Type h for help.");
        }
    }
    clear_document(&doc);
    puts("Goodbye.");
    return 0;
}
