#include "utils.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#define ISATTY _isatty
#define FILENO _fileno
#else
#include <unistd.h>
#define ISATTY isatty
#define FILENO fileno
#endif

static int g_colors_enabled = 0;

/* Initialize console UTF-8 & ANSI Virtual Terminal support safely */
void ui_init(void) {
    g_colors_enabled = 0;
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE && ISATTY(FILENO(stdout))) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode)) {
            if (SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
                g_colors_enabled = 1;
            }
        }
    }
#else
    if (ISATTY(FILENO(stdout))) {
        g_colors_enabled = 1;
    }
#endif
}

int ui_colors_enabled(void) {
    return g_colors_enabled;
}

void ui_clear_screen(void) {
    if (!ISATTY(FILENO(stdout))) {
        printf("\n");
        return;
    }
#ifdef _WIN32
    if (g_colors_enabled) {
        printf("\033[2J\033[H");
        fflush(stdout);
    } else {
        system("cls");
    }
#else
    printf("\033[2J\033[H");
    fflush(stdout);
#endif
}

void ui_pause(void) {
    if (!ISATTY(FILENO(stdin))) {
        return;
    }
    char dummy[16];
    printf("\n%sPress Enter to continue...%s", CLR_DIM, CLR_RESET);
    fflush(stdout);
    (void)fgets(dummy, sizeof(dummy), stdin);
}

void ui_print_divider(char ch, int width) {
    printf("%s", CLR_DIM);
    for (int i = 0; i < width; i++) {
        putchar(ch);
    }
    printf("%s\n", CLR_RESET);
}

void ui_print_header(const char *title, const char *subtitle) {
    printf("\n");
    ui_print_divider('=', 60);
    printf("%s%s  %s%s\n", CLR_BOLD, CLR_ACCENT, title, CLR_RESET);
    if (subtitle && subtitle[0] != '\0') {
        printf("%s  %s%s\n", CLR_DIM, subtitle, CLR_RESET);
    }
    ui_print_divider('=', 60);
}

void ui_print_success(const char *msg) {
    printf("\n%s[OK]%s %s\n", CLR_OK, CLR_RESET, msg);
}

void ui_print_warning(const char *msg) {
    printf("\n%s[!]%s %s\n", CLR_WARN, CLR_RESET, msg);
}

void ui_print_error(const char *msg) {
    printf("\n%s[ERR]%s %s\n", CLR_ERR, CLR_RESET, msg);
}

void ui_print_info(const char *msg) {
    printf("%s[i]%s %s\n", CLR_ACCENT, CLR_RESET, msg);
}

/* Remove leading and trailing whitespace in place */
void str_trim(char *str) {
    if (!str) return;
    size_t len = strlen(str);
    while (len > 0 && isspace((unsigned char)str[len - 1])) {
        str[--len] = '\0';
    }
    char *start = str;
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != str) {
        memmove(str, start, strlen(start) + 1);
    }
}

/* Portable case-insensitive string comparison */
int str_casecmp(const char *a, const char *b) {
    if (!a && !b) return 0;
    if (!a) return -1;
    if (!b) return 1;
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

/* Case-insensitive substring check */
int str_contains_ci(const char *haystack, const char *needle) {
    if (!haystack || !needle) return 0;
    if (needle[0] == '\0') return 1;
    size_t nlen = strlen(needle);
    for (const char *p = haystack; *p != '\0'; p++) {
        size_t i = 0;
        while (i < nlen && p[i] != '\0' &&
               tolower((unsigned char)p[i]) == tolower((unsigned char)needle[i])) {
            i++;
        }
        if (i == nlen) return 1;
    }
    return 0;
}

void str_copy_safe(char *dst, const char *src, size_t dst_size) {
    if (!dst || dst_size == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t len = strlen(src);
    if (len >= dst_size) len = dst_size - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
}

/* Read a line safely using fgets; drains remainder if input exceeded buffer.
   Returns 1 on success, 0 on EOF/error. */
int input_read_line(const char *prompt, char *buffer, size_t size) {
    if (!buffer || size == 0) return 0;
    if (prompt) {
        printf("%s%s%s", CLR_TEXT, prompt, CLR_RESET);
        fflush(stdout);
    }
    if (!fgets(buffer, (int)size, stdin)) {
        buffer[0] = '\0';
        return 0;
    }
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    } else if (len == size - 1) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* Discard overflow characters */
        }
    }
    str_trim(buffer);
    return 1;
}

int input_read_nonempty(const char *prompt, char *buffer, size_t size) {
    while (1) {
        if (!input_read_line(prompt, buffer, size)) {
            return 0;
        }
        if (buffer[0] != '\0') {
            return 1;
        }
        ui_print_warning("Input cannot be empty. Please try again.");
    }
}

/* Read a validated integer in [min_val, max_val]. Returns 1 on success, 0 on EOF. */
int input_read_int(const char *prompt, int min_val, int max_val, int *out_val) {
    char buf[64];
    while (1) {
        if (!input_read_line(prompt, buf, sizeof(buf))) {
            return 0;
        }
        if (buf[0] == '\0') {
            ui_print_warning("Please enter a valid number.");
            continue;
        }
        char *endptr = NULL;
        errno = 0;
        long val = strtol(buf, &endptr, 10);
        if (errno == ERANGE || endptr == buf || *endptr != '\0' ||
            val < INT_MIN || val > INT_MAX) {
            ui_print_warning("Invalid numeric input. Please enter an integer.");
            continue;
        }
        if ((int)val < min_val || (int)val > max_val) {
            printf("\n%s[!]%s Please enter a number between %d and %d.\n",
                   CLR_WARN, CLR_RESET, min_val, max_val);
            continue;
        }
        *out_val = (int)val;
        return 1;
    }
}

int input_confirm(const char *prompt) {
    char buf[16];
    while (1) {
        printf("%s%s (y/n): %s", CLR_WARN, prompt, CLR_RESET);
        fflush(stdout);
        if (!input_read_line(NULL, buf, sizeof(buf))) {
            return 0;
        }
        if (str_casecmp(buf, "y") == 0 || str_casecmp(buf, "yes") == 0) {
            return 1;
        }
        if (str_casecmp(buf, "n") == 0 || str_casecmp(buf, "no") == 0) {
            return 0;
        }
        ui_print_warning("Please enter 'y' for yes or 'n' for no.");
    }
}

void format_duration(int total_seconds, char *buf, size_t buf_size) {
    if (total_seconds < 0) total_seconds = 0;
    int hours = total_seconds / 3600;
    int mins  = (total_seconds % 3600) / 60;
    int secs  = total_seconds % 60;
    if (hours > 0) {
        snprintf(buf, buf_size, "%dh %02dm %02ds", hours, mins, secs);
    } else {
        snprintf(buf, buf_size, "%02d:%02d", mins, secs);
    }
}

void get_current_timestamp(char *buf, size_t buf_size) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    if (!t) {
        str_copy_safe(buf, "Unknown", buf_size);
        return;
    }
    strftime(buf, buf_size, "%Y-%m-%d %H:%M:%S", t);
}

int song_total_seconds(const Song *song) {
    if (!song) return 0;
    return (song->duration_min * 60) + song->duration_sec;
}

static void print_truncated(const char *str, int width) {
    if (!str) str = "";
    int len = (int)strlen(str);
    if (len <= width) {
        printf("%-*s", width, str);
    } else if (width > 3) {
        printf("%.*s...", width - 3, str);
    } else {
        printf("%.*s", width, str);
    }
}

void print_song_table_header(void) {
    printf("%s", CLR_ACCENT);
    printf("%-4s %-24s %-18s %-12s %-7s %-6s %-3s\n",
           "ID", "TITLE", "ARTIST", "GENRE", "LENGTH", "PLAYS", "FAV");
    printf("%s", CLR_RESET);
    ui_print_divider('-', 79);
}

void print_song_row(const Song *song, int is_fav) {
    if (!song) return;
    char dur[16];
    snprintf(dur, sizeof(dur), "%02d:%02d", song->duration_min, song->duration_sec);
    printf("%-4d ", song->id);
    print_truncated(song->title, 24);
    putchar(' ');
    print_truncated(song->artist, 18);
    putchar(' ');
    print_truncated(song->genre, 12);
    printf(" %-7s %-6d %s%s%s\n",
           dur, song->play_count,
           is_fav ? CLR_ACCENT : CLR_DIM,
           is_fav ? "*" : "-",
           CLR_RESET);
}

void print_song_detail(const Song *song, int is_fav) {
    if (!song) return;
    printf("\n");
    ui_print_divider('-', 48);
    printf("  %sID       :%s %d\n", CLR_DIM, CLR_RESET, song->id);
    printf("  %sTitle    :%s %s%s%s\n", CLR_DIM, CLR_RESET, CLR_BOLD, song->title, CLR_RESET);
    printf("  %sArtist   :%s %s\n", CLR_DIM, CLR_RESET, song->artist);
    printf("  %sAlbum    :%s %s\n", CLR_DIM, CLR_RESET, song->album);
    printf("  %sGenre    :%s %s\n", CLR_DIM, CLR_RESET, song->genre);
    printf("  %sDuration :%s %02d:%02d\n", CLR_DIM, CLR_RESET, song->duration_min, song->duration_sec);
    printf("  %sPlays    :%s %d\n", CLR_DIM, CLR_RESET, song->play_count);
    printf("  %sFavourite:%s %s\n", CLR_DIM, CLR_RESET, is_fav ? "Yes (*)" : "No");
    ui_print_divider('-', 48);
}
