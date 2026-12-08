#include "lang.h"
#include <string.h>
#include <windows.h>

static int g_lang = LANG_ZH;

void lang_set(int lang) { g_lang = lang == LANG_EN ? LANG_EN : LANG_ZH; }
int  lang_get(void) { return g_lang; }

int lang_detect_system(void) {
	LANGID id = GetUserDefaultUILanguage();
	return PRIMARYLANGID(id) == LANG_CHINESE ? LANG_ZH : LANG_EN;
}

const char *L(const char *key) {
	int lo = 0, hi = kLangCount - 1;
	while (lo <= hi) {
		int mid = (lo + hi) / 2;
		int c = strcmp(key, kLangTable[mid].key);
		if (c == 0) return g_lang == LANG_EN ? kLangTable[mid].en : kLangTable[mid].zh;
		if (c < 0) hi = mid - 1; else lo = mid + 1;
	}
	return key;
}

#include <stdarg.h>
#include <stdio.h>

/* 花括号格式化：{0}..{7} 用字符串参数替换（TLS 环形缓冲，免手动管理内存） */
const char *LF(const char *key, ...) {
	__declspec(thread) static char ring[4][2048];
	__declspec(thread) static int pos;
	char *out = ring[pos];
	pos = (pos + 1) & 3;
	const char *fmt = L(key);
	va_list ap;
	va_start(ap, key);
	const char *args[8] = {0};
	for (int i = 0; i < 8; i++) {
		args[i] = va_arg(ap, const char *);
		if (!args[i]) args[i] = "";
	}
	va_end(ap);
	size_t n = 0, cap = sizeof ring[0] - 1;
	for (const char *p = fmt; *p && n < cap;) {
		if (p[0] == '{' && p[1] >= '0' && p[1] <= '7' && p[2] == '}') {
			const char *a = args[p[1] - '0'];
			while (*a && n < cap) out[n++] = *a++;
			p += 3;
		} else out[n++] = *p++;
	}
	out[n] = 0;
	return out;
}
