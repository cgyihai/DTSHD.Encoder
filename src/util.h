#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <windows.h>

typedef struct Sb {
	char  *p;
	size_t n, cap;
} Sb;

void  sb_init(Sb *s);
void  sb_free(Sb *s);
void  sb_clear(Sb *s);
void  sb_putn(Sb *s, const char *t, size_t n);
void  sb_puts(Sb *s, const char *t);
void  sb_putc(Sb *s, char c);
void  sb_printf(Sb *s, const char *fmt, ...);
char *sb_take(Sb *s);
const char *sb_str(Sb *s);

char    *sdup(const char *s);
void     sset(char **slot, const char *s);
bool     sempty(const char *s);
bool     streq_i(const char *a, const char *b);
bool     starts_i(const char *s, const char *prefix);
bool     ends_i(const char *s, const char *suffix);
char    *strtrim(char *s);
char    *trimmed_dup(const char *s);

wchar_t *u2w(const char *u8);
char    *w2u(const wchar_t *w);
char    *u2ansi(const char *u8, bool *lossy);
char    *ansi2u(const char *a, size_t n);

bool        path_exists(const char *u8);
bool        dir_exists(const char *u8);
int64_t     file_size(const char *u8);
char       *path_join(const char *a, const char *b);
const char *path_filename(const char *p);
char       *path_dirname(const char *p);
char       *path_change_ext(const char *p, const char *ext);
const char *path_ext(const char *p);
char       *path_stem(const char *p);
char       *path_full(const char *p);
bool        mkdirs(const char *u8dir);
char       *read_file(const char *u8, size_t *len);
bool        write_file(const char *u8, const void *data, size_t len);
char       *exe_dir(void);
char       *known_dir_local_appdata(void);
void        open_shell(const char *target);
void        explorer_select(const char *path);
double      now_ms(void);

int         natural_cmp(const char *a, const char *b);
