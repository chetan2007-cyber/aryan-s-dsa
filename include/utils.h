#ifndef UTILS_H
#define UTILS_H

#include "types.h"

/* Minimalist ANSI terminal palette (soft lavender accent + neutral greys) */
#define CLR_RESET   (ui_colors_enabled() ? "\033[0m"           : "")
#define CLR_ACCENT  (ui_colors_enabled() ? "\033[38;5;141m"    : "") /* Muted lavender */
#define CLR_BOLD    (ui_colors_enabled() ? "\033[1m"           : "")
#define CLR_DIM     (ui_colors_enabled() ? "\033[38;5;244m"    : "") /* Soft grey */
#define CLR_TEXT    (ui_colors_enabled() ? "\033[38;5;252m"    : "") /* Off-white / light grey */
#define CLR_OK      (ui_colors_enabled() ? "\033[38;5;114m"    : "") /* Muted sage green */
#define CLR_WARN    (ui_colors_enabled() ? "\033[38;5;222m"    : "") /* Soft warm amber */
#define CLR_ERR     (ui_colors_enabled() ? "\033[38;5;203m"    : "") /* Soft coral red */

/* Terminal initialization & styling */
void ui_init(void);
int  ui_colors_enabled(void);
void ui_clear_screen(void);
void ui_pause(void);
void ui_print_header(const char *title, const char *subtitle);
void ui_print_divider(char ch, int width);
void ui_print_success(const char *msg);
void ui_print_warning(const char *msg);
void ui_print_error(const char *msg);
void ui_print_info(const char *msg);

/* Safe input helpers (never mix scanf and fgets) */
int  input_read_line(const char *prompt, char *buffer, size_t size);
int  input_read_nonempty(const char *prompt, char *buffer, size_t size);
int  input_read_int(const char *prompt, int min_val, int max_val, int *out_val);
int  input_confirm(const char *prompt);

/* String & time helpers */
void str_trim(char *str);
int  str_casecmp(const char *a, const char *b);
int  str_contains_ci(const char *haystack, const char *needle);
void str_copy_safe(char *dst, const char *src, size_t dst_size);
void format_duration(int total_seconds, char *buf, size_t buf_size);
void get_current_timestamp(char *buf, size_t buf_size);
int  song_total_seconds(const Song *song);
void print_song_table_header(void);
void print_song_row(const Song *song, int is_fav);
void print_song_detail(const Song *song, int is_fav);

#endif /* UTILS_H */
