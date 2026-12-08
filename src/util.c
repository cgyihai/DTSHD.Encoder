#include "util.h"
#include <ctype.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void sb_init(Sb *s) { s->p = NULL; s->n = s->cap = 0; }
void sb_free(Sb *s) { free(s->p); sb_init(s); }
void sb_clear(Sb *s) { s->n = 0; if (s->p) s->p[0] = 0; }

static void sb_reserve(Sb *s, size_t extra) {
	if (s->n + extra + 1 <= s->cap) return;
	size_t cap = s->cap ? s->cap : 256;
	while (cap < s->n + extra + 1) cap *= 2;
	char *np = (char *) realloc(s->p, cap);
	if (!np) return;
	s->p = np;
	s->cap = cap;
}

void sb_putn(Sb *s, const char *t, size_t n) {
	if (!t || !n) return;
	sb_reserve(s, n);
	if (s->n + n + 1 > s->cap) return;
	memcpy(s->p + s->n, t, n);
	s->n += n;
	s->p[s->n] = 0;
}
void sb_puts(Sb *s, const char *t) { if (t) sb_putn(s, t, strlen(t)); }
void sb_putc(Sb *s, char c) { sb_putn(s, &c, 1); }

void sb_printf(Sb *s, const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	char buf[1024];
	int n = vsnprintf(buf, sizeof buf, fmt, ap);
	va_end(ap);
	if (n < 0) return;
	if ((size_t) n < sizeof buf) { sb_putn(s, buf, (size_t) n); return; }
	char *big = (char *) malloc((size_t) n + 1);
	if (!big) return;
	va_start(ap, fmt);
	vsnprintf(big, (size_t) n + 1, fmt, ap);
	va_end(ap);
	sb_putn(s, big, (size_t) n);
	free(big);
}
char *sb_take(Sb *s) {
	if (!s->p) return sdup("");
	char *r = s->p;
	sb_init(s);
	return r;
}
const char *sb_str(Sb *s) { return s->p ? s->p : ""; }

char *sdup(const char *s) {
	if (!s) s = "";
	size_t n = strlen(s);
	char *r = (char *) malloc(n + 1);
	if (r) memcpy(r, s, n + 1);
	return r;
}
void sset(char **slot, const char *s) {
	char *n = sdup(s);
	free(*slot);
	*slot = n;
}
bool sempty(const char *s) { return !s || !*s; }
bool streq_i(const char *a, const char *b) { return _stricmp(a ? a : "", b ? b : "") == 0; }
bool starts_i(const char *s, const char *p) { return s && p && _strnicmp(s, p, strlen(p)) == 0; }
bool ends_i(const char *s, const char *x) {
	size_t a = s ? strlen(s) : 0, b = x ? strlen(x) : 0;
	return a >= b && _stricmp(s + a - b, x) == 0;
}
char *strtrim(char *s) {
	while (*s && isspace((unsigned char) *s)) s++;
	size_t n = strlen(s);
	while (n && isspace((unsigned char) s[n - 1])) s[--n] = 0;
	return s;
}
char *trimmed_dup(const char *s) {
	char *d = sdup(s);
	char *t = strtrim(d);
	if (t != d) memmove(d, t, strlen(t) + 1);
	return d;
}

wchar_t *u2w(const char *u8) {
	if (!u8) u8 = "";
	int n = MultiByteToWideChar(CP_UTF8, 0, u8, -1, NULL, 0);
	wchar_t *w = (wchar_t *) malloc(sizeof(wchar_t) * (size_t) (n > 0 ? n : 1));
	if (!w) return NULL;
	if (n > 0) MultiByteToWideChar(CP_UTF8, 0, u8, -1, w, n); else w[0] = 0;
	return w;
}
char *w2u(const wchar_t *w) {
	if (!w) w = L"";
	int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
	char *s = (char *) malloc((size_t) (n > 0 ? n : 1));
	if (!s) return NULL;
	if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL); else s[0] = 0;
	return s;
}
char *u2ansi(const char *u8, bool *lossy) {
	wchar_t *w = u2w(u8);
	if (lossy) *lossy = false;
	int n = WideCharToMultiByte(CP_ACP, 0, w, -1, NULL, 0, NULL, NULL);
	char *a = (char *) malloc((size_t) (n > 0 ? n : 1));
	if (a) {
		BOOL used = FALSE;
		if (n > 0) WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, w, -1, a, n, NULL, &used); else a[0] = 0;
		if (lossy) *lossy = used != FALSE;
	}
	free(w);
	return a;
}
char *ansi2u(const char *a, size_t len) {
	int wn = MultiByteToWideChar(CP_ACP, 0, a, (int) len, NULL, 0);
	wchar_t *w = (wchar_t *) calloc((size_t) wn + 1, sizeof(wchar_t));
	if (!w) return sdup("");
	MultiByteToWideChar(CP_ACP, 0, a, (int) len, w, wn);
	char *u = w2u(w);
	free(w);
	return u;
}

bool path_exists(const char *u8) {
	if (sempty(u8)) return false;
	wchar_t *w = u2w(u8);
	DWORD a = GetFileAttributesW(w);
	free(w);
	return a != INVALID_FILE_ATTRIBUTES;
}
bool dir_exists(const char *u8) {
	if (sempty(u8)) return false;
	wchar_t *w = u2w(u8);
	DWORD a = GetFileAttributesW(w);
	free(w);
	return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
int64_t file_size(const char *u8) {
	wchar_t *w = u2w(u8);
	WIN32_FILE_ATTRIBUTE_DATA d;
	int64_t r = -1;
	if (GetFileAttributesExW(w, GetFileExInfoStandard, &d) && !(d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
		r = ((int64_t) d.nFileSizeHigh << 32) | d.nFileSizeLow;
	free(w);
	return r;
}
char *path_join(const char *a, const char *b) {
	Sb s; sb_init(&s);
	sb_puts(&s, a);
	size_t n = s.n;
	if (n && s.p[n - 1] != '\\' && s.p[n - 1] != '/') sb_putc(&s, '\\');
	sb_puts(&s, b);
	return sb_take(&s);
}
const char *path_filename(const char *p) {
	const char *a = strrchr(p, '\\'), *b = strrchr(p, '/');
	const char *s = a > b ? a : b;
	return s ? s + 1 : p;
}
char *path_dirname(const char *p) {
	const char *f = path_filename(p);
	size_t n = (size_t) (f - p);
	if (n > 1 && (p[n - 1] == '\\' || p[n - 1] == '/') && !(n == 3 && p[1] == ':')) n--;
	char *d = (char *) malloc(n + 1);
	if (!d) return sdup("");
	memcpy(d, p, n);
	d[n] = 0;
	return d;
}
const char *path_ext(const char *p) {
	const char *f = path_filename(p);
	const char *d = strrchr(f, '.');
	return d ? d : "";
}
char *path_stem(const char *p) {
	const char *f = path_filename(p);
	const char *d = strrchr(f, '.');
	size_t n = d ? (size_t) (d - f) : strlen(f);
	char *r = (char *) malloc(n + 1);
	if (!r) return sdup("");
	memcpy(r, f, n);
	r[n] = 0;
	return r;
}
char *path_change_ext(const char *p, const char *ext) {
	const char *f = path_filename(p);
	const char *d = strrchr(f, '.');
	size_t n = d ? (size_t) (d - p) : strlen(p);
	Sb s; sb_init(&s);
	sb_putn(&s, p, n);
	sb_puts(&s, ext);
	return sb_take(&s);
}
char *path_full(const char *p) {
	wchar_t *w = u2w(p);
	wchar_t buf[2048];
	DWORD n = GetFullPathNameW(w, 2048, buf, NULL);
	free(w);
	if (n == 0 || n >= 2048) return sdup(p);
	return w2u(buf);
}
bool mkdirs(const char *u8dir) {
	if (sempty(u8dir)) return false;
	wchar_t *w = u2w(u8dir);
	wchar_t *full = (wchar_t *) calloc(2048, sizeof(wchar_t));
	DWORD n = GetFullPathNameW(w, 2048, full, NULL);
	free(w);
	if (!n || n >= 2048) { free(full); return false; }
	for (wchar_t *c = full + 3; *c; c++) {
		if (*c == L'\\' || *c == L'/') {
			wchar_t t = *c;
			*c = 0;
			CreateDirectoryW(full, NULL);
			*c = t;
		}
	}
	CreateDirectoryW(full, NULL);
	DWORD a = GetFileAttributesW(full);
	free(full);
	return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
char *read_file(const char *u8, size_t *len) {
	wchar_t *w = u2w(u8);
	HANDLE h = CreateFileW(w, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
	free(w);
	if (h == INVALID_HANDLE_VALUE) return NULL;
	LARGE_INTEGER sz;
	if (!GetFileSizeEx(h, &sz) || sz.QuadPart > (256ll << 20)) { CloseHandle(h); return NULL; }
	char *buf = (char *) malloc((size_t) sz.QuadPart + 1);
	DWORD got = 0;
	if (!buf || (sz.QuadPart && !ReadFile(h, buf, (DWORD) sz.QuadPart, &got, NULL))) { free(buf); CloseHandle(h); return NULL; }
	CloseHandle(h);
	buf[got] = 0;
	if (len) *len = got;
	return buf;
}
bool write_file(const char *u8, const void *data, size_t len) {
	wchar_t *w = u2w(u8);
	HANDLE h = CreateFileW(w, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	free(w);
	if (h == INVALID_HANDLE_VALUE) return false;
	DWORD put = 0;
	bool ok = len == 0 || WriteFile(h, data, (DWORD) len, &put, NULL);
	CloseHandle(h);
	return ok;
}
char *exe_dir(void) {
	wchar_t buf[2048];
	DWORD n = GetModuleFileNameW(NULL, buf, 2048);
	if (!n) return sdup(".");
	while (n && buf[n - 1] != L'\\') n--;
	if (n) buf[n - 1] = 0;
	return w2u(buf);
}
char *known_dir_local_appdata(void) {
	PWSTR p = NULL;
	if (SHGetKnownFolderPath(&FOLDERID_LocalAppData, 0, NULL, &p) != S_OK) return sdup(".");
	char *r = w2u(p);
	CoTaskMemFree(p);
	return r;
}
void open_shell(const char *target) {
	wchar_t *w = u2w(target);
	ShellExecuteW(NULL, L"open", w, NULL, NULL, SW_SHOWNORMAL);
	free(w);
}
void explorer_select(const char *path) {
	Sb s; sb_init(&s);
	sb_printf(&s, "/select,\"%s\"", path);
	wchar_t *w = u2w(s.p);
	ShellExecuteW(NULL, L"open", L"explorer.exe", w, NULL, SW_SHOWNORMAL);
	free(w);
	sb_free(&s);
}
double now_ms(void) {
	LARGE_INTEGER f, c;
	QueryPerformanceFrequency(&f);
	QueryPerformanceCounter(&c);
	return (double) c.QuadPart * 1000.0 / (double) f.QuadPart;
}

int natural_cmp(const char *a, const char *b) {
	while (*a && *b) {
		if (isdigit((unsigned char) *a) && isdigit((unsigned char) *b)) {
			const char *sa = a, *sb = b;
			while (isdigit((unsigned char) *a)) a++;
			while (isdigit((unsigned char) *b)) b++;
			while (*sa == '0' && sa + 1 < a) sa++;
			while (*sb == '0' && sb + 1 < b) sb++;
			size_t la = (size_t) (a - sa), lb = (size_t) (b - sb);
			if (la != lb) return la < lb ? -1 : 1;
			int c = strncmp(sa, sb, la);
			if (c) return c;
		} else {
			int ca = toupper((unsigned char) *a), cb = toupper((unsigned char) *b);
			if (ca != cb) return ca < cb ? -1 : 1;
			a++; b++;
		}
	}
	if (*a) return 1;
	if (*b) return -1;
	return 0;
}
