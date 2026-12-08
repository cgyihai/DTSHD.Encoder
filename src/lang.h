#pragma once
typedef struct LangEntry { const char *key, *zh, *en; } LangEntry;
extern const LangEntry kLangTable[];
extern const int kLangCount;

enum { LANG_ZH = 0, LANG_EN = 1 };

void        lang_set(int lang);
int         lang_get(void);
int         lang_detect_system(void);
const char *L(const char *key);
/* 花括号格式化，参数全部为 const char*（按模板中 {0}..{n} 数量传参） */
const char *LF(const char *key, ...);
