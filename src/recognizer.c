#include "recognizer.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 移植自 Services/ChannelRecognizer.cs */
typedef struct AliasRow { SpeakerRole role; const char *aliases[16]; } AliasRow;
static const AliasRow kAlias[] = {
	{SR_L, {"L", "FL", "Left", "FrontLeft", "LeftFront", "Lo", "左", "左声道", "左前", "前左", "左主", NULL}},
	{SR_R, {"R", "FR", "Right", "FrontRight", "RightFront", "Ro", "右", "右声道", "右前", "前右", "右主", NULL}},
	{SR_C, {"C", "FC", "Center", "Centre", "Ctr", "Cntr", "Cen", "FrontCenter", "Mono", "M", "中", "中置", "中央", "中间", NULL}},
	{SR_LFE, {"LFE", "LFE1", "SW", "Sub", "Subwoofer", "Boom", "低音", "重低音", "超低音", "低频", NULL}},
	{SR_Lt, {"Lt", NULL}},
	{SR_Rt, {"Rt", NULL}},
	{SR_SideL, {"Ls", "SL", "Lss", "SideLeft", "LeftSide", "LeftSurround", "SurroundLeft", "LSurround", "LSur", "Lsd", "左环", "左环绕", "左侧", "左侧环绕", "左环绕声", NULL}},
	{SR_SideR, {"Rs", "SR", "Rss", "SideRight", "RightSide", "RightSurround", "SurroundRight", "RSurround", "RSur", "Rsd", "右环", "右环绕", "右侧", "右侧环绕", "右环绕声", NULL}},
	{SR_BackL, {"Lsr", "Lrs", "Lb", "BL", "RL", "SBL", "BackLeft", "RearLeft", "LeftBack", "LeftRear", "LeftRearSurround", "LeftBackSurround", "左后", "后左", "左后环绕", "左后环"}},
	{SR_BackR, {"Rsr", "Rrs", "Rb", "BR", "RR", "SBR", "BackRight", "RearRight", "RightBack", "RightRear", "RightRearSurround", "RightBackSurround", "右后", "后右", "右后环绕", "右后环"}},
	{SR_BackC, {"Cs", "BC", "S", "Cb", "Bc", "BackCenter", "RearCenter", "CenterSurround", "SurroundCenter", "SurroundBack", "后中", "后中置", "中后", NULL}},
	{SR_WideL, {"Lw", "FLW", "WL", "FLC", "WideLeft", "LeftWide", "左宽", NULL}},
	{SR_WideR, {"Rw", "FRW", "WR", "FRC", "WideRight", "RightWide", "右宽", NULL}},
	{SR_HeightL, {"Lh", "TFL", "Lvh", "FLH", "TopFrontLeft", "HeightLeft", "LeftHeight", "左上", "左天空", NULL}},
	{SR_HeightR, {"Rh", "TFR", "Rvh", "FRH", "TopFrontRight", "HeightRight", "RightHeight", "右上", "右天空", NULL}},
	{SR_HeightSideL, {"Lhs", "TSL", "TopSideLeft", "左侧上", NULL}},
	{SR_HeightSideR, {"Rhs", "TSR", "TopSideRight", "右侧上", NULL}},
	{SR_Top, {"Oh", "TC", "Ts", "Top", "TopCenter", "Overhead", "VoG", "顶置", "头顶", NULL}},
	{SR_HeightC, {"Ch", "TFC", "Cvh", "Chf", "TopFrontCenter", "CenterHeight", "中上", NULL}},
};
#define NALIAS ((int) (sizeof kAlias / sizeof kAlias[0]))

static const char *kRoleName[SR_COUNT] = {"L", "R", "C", "LFE", "Lt", "Rt", "SideL", "SideR", "BackL", "BackR", "BackC", "WideL", "WideR",
                                          "HeightL", "HeightR", "HeightSideL", "HeightSideR", "Top", "HeightC"};

typedef struct LabelRole { const char *label; SpeakerRole roles[2]; int n; } LabelRole;
static const LabelRole kLabelRoles[] = {
	{"L", {SR_L}, 1}, {"R", {SR_R}, 1}, {"C", {SR_C}, 1}, {"LFE", {SR_LFE}, 1},
	{"Lo", {SR_L, SR_Lt}, 2}, {"Ro", {SR_R, SR_Rt}, 2}, {"Lt", {SR_Lt, SR_L}, 2}, {"Rt", {SR_Rt, SR_R}, 2},
	{"Ls", {SR_SideL, SR_BackL}, 2}, {"Rs", {SR_SideR, SR_BackR}, 2}, {"Lss", {SR_SideL}, 1}, {"Rss", {SR_SideR}, 1},
	{"Lsr", {SR_BackL}, 1}, {"Rsr", {SR_BackR}, 1}, {"S", {SR_BackC}, 1}, {"Cs", {SR_BackC}, 1},
	{"Lw", {SR_WideL}, 1}, {"Rw", {SR_WideR}, 1}, {"Lh", {SR_HeightL}, 1}, {"Rh", {SR_HeightR}, 1},
	{"Lhs", {SR_HeightSideL}, 1}, {"Rhs", {SR_HeightSideR}, 1}, {"Oh", {SR_Top}, 1}, {"Ch", {SR_HeightC}, 1},
};
static const LabelRole *label_roles(const char *label) {
	for (size_t i = 0; i < sizeof kLabelRoles / sizeof kLabelRoles[0]; i++) if (!strcmp(kLabelRoles[i].label, label)) return &kLabelRoles[i];
	return NULL;
}

static int cp_count(const char *s) { int n = 0; for (; *s; s++) if ((*s & 0xC0) != 0x80) n++; return n; }
static int decode_cp(const char *s, int *len) {
	unsigned char c = (unsigned char) s[0];
	if (c < 0x80) { *len = 1; return c; }
	if ((c >> 5) == 6) { *len = 2; return ((c & 0x1F) << 6) | (s[1] & 0x3F); }
	if ((c >> 4) == 14) { *len = 3; return ((c & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F); }
	*len = 4;
	return ((c & 0x07) << 18) | ((s[1] & 0x3F) << 12) | ((s[2] & 0x3F) << 6) | (s[3] & 0x3F);
}
static bool is_cjk(int cp) { return cp >= 0x3400 && cp <= 0x9FFF; }
static bool is_sep_cp(int cp) {
	switch (cp) {
	case '_': case '-': case '.': case ' ': case '(': case ')': case '[': case ']': case '{': case '}': case '+': case ',':
	case '#': case '&': case '@': case '=': case '~': case 0x3001: case 0xFF08: case 0xFF09: case 0x3010: case 0x3011: case 0xB7:
		return true;
	}
	return false;
}

/* 别名查找（不区分大小写，先到先得） */
static bool alias_lookup(const char *text, SpeakerRole *role) {
	for (int i = 0; i < NALIAS; i++)
		for (int k = 0; k < 16 && kAlias[i].aliases[k]; k++)
			if (_stricmp(kAlias[i].aliases[k], text) == 0) { *role = kAlias[i].role; return true; }
	return false;
}

typedef struct Tok { int start, len; } Tok;
static int tokenize(const char *name, Tok *out, int cap) {
	int n = 0, i = 0, L = (int) strlen(name);
	while (i < L) {
		while (i < L) { int l; int cp = decode_cp(name + i, &l); if (!is_sep_cp(cp)) break; i += l; }
		int s = i;
		while (i < L) { int l; int cp = decode_cp(name + i, &l); if (is_sep_cp(cp)) break; i += l; }
		if (i > s && n < cap) { out[n].start = s; out[n].len = i - s; n++; }
	}
	return n;
}

static void make_stem(const char *name, int start, int len, char *out, size_t cap) {
	Sb s; sb_init(&s);
	sb_putn(&s, name, (size_t) start);
	sb_putc(&s, '\x01');
	sb_puts(&s, name + start + len);
	for (char *c = s.p; c && *c; c++) if ((unsigned char) *c < 0x80) *c = (char) tolower((unsigned char) *c);
	snprintf(out, cap, "%s", sb_str(&s));
	sb_free(&s);
}

bool rec_detect(const char *path, ChannelMatch *out) {
	char *name = path_stem(path);
	if (!name[0]) { free(name); return false; }
	Tok toks[64];
	int nt = tokenize(name, toks, 64);
	bool found = false;
	for (int i = nt - 1; i >= 0 && !found; i--) {
		if (i > 0) {
			char joined[256];
			snprintf(joined, sizeof joined, "%.*s%.*s", toks[i - 1].len, name + toks[i - 1].start, toks[i].len, name + toks[i].start);
			SpeakerRole r;
			if (cp_count(joined) > 3 && alias_lookup(joined, &r)) {
				int start = toks[i - 1].start, end = toks[i].start + toks[i].len;
				out->role = r;
				snprintf(out->token, sizeof out->token, "%.*s", end - start, name + start);
				make_stem(name, start, end - start, out->stem, sizeof out->stem);
				found = true;
				break;
			}
		}
		char t[128];
		snprintf(t, sizeof t, "%.*s", toks[i].len, name + toks[i].start);
		SpeakerRole r;
		if (alias_lookup(t, &r)) {
			out->role = r;
			snprintf(out->token, sizeof out->token, "%s", t);
			make_stem(name, toks[i].start, toks[i].len, out->stem, sizeof out->stem);
			found = true;
		}
	}
	if (!found && nt > 0) {
		/* 无分隔符：MovieFL / MovieLsr / 电影左 —— 只看最后一个词，按别名长度降序结尾匹配 */
		const Tok *t = &toks[nt - 1];
		const char *text = name + t->start;
		int tcp = cp_count(text);
		int best_len = -1, best_i = -1, best_k = -1;
		for (int len = 64; len >= 1 && best_i < 0; len--) {
			for (int i = 0; i < NALIAS && best_i < 0; i++)
				for (int k = 0; k < 16 && kAlias[i].aliases[k]; k++) {
					const char *a = kAlias[i].aliases[k];
					if (cp_count(a) != len) continue;
					if (tcp <= len) continue;
					size_t la = strlen(a);
					if ((size_t) t->len < la || strncmp(text + t->len - la, a, la) != 0) continue;
					int l1;
					int first = decode_cp(a, &l1);
					const char *pp = text + t->len - la - 1;
					while (pp > text && (*pp & 0xC0) == 0x80) pp--;
					int l2;
					int prev = decode_cp(pp, &l2);
					bool cjk = is_cjk(first);
					bool camel = first < 0x80 && isupper(first) && ((prev < 0x80 && (islower(prev) || isdigit(prev))) || is_cjk(prev));
					if (!cjk && !camel) continue;
					best_len = len; best_i = i; best_k = k;
					break;
				}
		}
		if (best_i >= 0) {
			const char *a = kAlias[best_i].aliases[best_k];
			int start = t->start + t->len - (int) strlen(a);
			out->role = kAlias[best_i].role;
			snprintf(out->token, sizeof out->token, "%s", a);
			make_stem(name, start, (int) strlen(a), out->stem, sizeof out->stem);
			found = true;
		}
		(void) best_len;
	}
	free(name);
	return found;
}

typedef struct FName { char *path; } FName;
static int cmp_fname(const void *a, const void *b) { return _stricmp(((const FName *) a)->path, ((const FName *) b)->path); }

int rec_find_siblings(const char *path, ImportItem *out, int cap) {
	ChannelMatch self;
	if (!rec_detect(path, &self)) return 0;
	int n = 0;
	out[n].match = self;
	out[n].path = sdup(path);
	n++;
	char *full = path_full(path);
	char *dir = path_dirname(full);
	const char *ext = path_ext(path);
	bool seen[SR_COUNT] = {0};
	seen[self.role] = true;
	char *pat = path_join(dir, "*");
	wchar_t *wpat = u2w(pat);
	WIN32_FIND_DATAW fd;
	HANDLE h = FindFirstFileW(wpat, &fd);
	FName *names = NULL;
	int nn = 0, ncap = 0;
	if (h != INVALID_HANDLE_VALUE) {
		do {
			if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
			char *u = w2u(fd.cFileName);
			char *fp = path_join(dir, u);
			free(u);
			if (nn == ncap) { ncap = ncap ? ncap * 2 : 64; names = (FName *) realloc(names, sizeof(FName) * (size_t) ncap); }
			names[nn++].path = fp;
		} while (FindNextFileW(h, &fd));
		FindClose(h);
	}
	qsort(names, (size_t) nn, sizeof(FName), cmp_fname);
	for (int i = 0; i < nn; i++) {
		const char *f = names[i].path;
		if (n < cap && !streq_i(f, path) && !streq_i(f, full) && streq_i(path_ext(f), ext)) {
			ChannelMatch m;
			if (rec_detect(f, &m) && !strcmp(m.stem, self.stem) && !seen[m.role]) {
				seen[m.role] = true;
				out[n].match = m;
				out[n].path = sdup(f);
				n++;
			}
		}
		free(names[i].path);
	}
	free(names); free(wpat); free(pat); free(dir); free(full);
	return n;
}

/* ---------- 布局选择 + 分配 ---------- */
typedef struct Eval { ChannelAssignment a; int score, empty; } Eval;

static void evaluate(const ImportItem *items, int n, int layout, Eval *ev) {
	memset(ev, 0, sizeof *ev);
	ev->a.layout = layout;
	char labels[12][8];
	int nl = layout_labels(layout_by_id(layout), labels, 12);
	struct Opt { int item; int label; int score; } opts[MAX_ITEMS * 12];
	int no = 0;
	for (int i = 0; i < n; i++) {
		for (int l = 0; l < nl; l++) {
			const LabelRole *lr = label_roles(labels[l]);
			if (!lr) continue;
			int idx = -1;
			for (int k = 0; k < lr->n; k++) if (lr->roles[k] == items[i].match.role) idx = k;
			if (idx < 0) continue;
			int score = _stricmp(items[i].match.token, labels[l]) == 0 ? 3 : idx == 0 ? 2 : 1;
			opts[no++] = (struct Opt) {i, l, score};
		}
	}
	/* 稳定按分数降序 */
	for (int i = 1; i < no; i++) {
		struct Opt t = opts[i];
		int j = i - 1;
		while (j >= 0 && opts[j].score < t.score) { opts[j + 1] = opts[j]; j--; }
		opts[j + 1] = t;
	}
	bool used_item[MAX_ITEMS] = {0}, used_label[12] = {0};
	int total = 0, nassigned = 0;
	ev->a.nlabel = 0;
	for (int o = 0; o < no; o++) {
		if (used_item[opts[o].item] || used_label[opts[o].label]) continue;
		used_item[opts[o].item] = true;
		used_label[opts[o].label] = true;
		total += opts[o].score;
		nassigned++;
		strcpy(ev->a.label[ev->a.nlabel], labels[opts[o].label]);
		ev->a.path[ev->a.nlabel] = items[opts[o].item].path;
		ev->a.nlabel++;
	}
	for (int i = 0; i < n; i++) if (!used_item[i]) ev->a.unassigned[ev->a.nunassigned++] = items[i].path;
	ev->score = total;
	ev->empty = nl - nassigned;
	ev->a.perfect = ev->a.nunassigned == 0 && ev->empty == 0;
}

static const int kPreferred[] = {CL_PA_71_LssRss_LsrRsr, CL_PA_70, CL_PA_61_ES_Discrete, CL_PA_60_ES_Discrete, CL_PA_51, CL_PA_20_LoRo};
static int rank_of(int l, int cur) {
	if (l == cur) return -1;
	for (int i = 0; i < 6; i++) if (kPreferred[i] == l) return i;
	return 100 + l;
}

void rec_assign(const ImportItem *items, int n, int current, bool auto_layout, ChannelAssignment *out) {
	Eval cands[LAYOUT_COUNT];
	if (!auto_layout || n < 2) { evaluate(items, n, current, &cands[0]); *out = cands[0].a; return; }
	bool cur_lbr = current <= 3;
	int nc = 0;
	for (int i = 0; i < LAYOUT_COUNT; i++) {
		int l = kLayouts[i].id;
		if (l == current || ((l <= 3) == cur_lbr)) evaluate(items, n, l, &cands[nc++]);
	}
	int best = -1;
	for (int i = 0; i < nc; i++) {
		if (!cands[i].a.perfect) continue;
		if (best < 0 || cands[i].score > cands[best].score
		    || (cands[i].score == cands[best].score && rank_of(cands[i].a.layout, current) < rank_of(cands[best].a.layout, current)))
			best = i;
	}
	if (best >= 0) { *out = cands[best].a; return; }
	int cur = -1;
	for (int i = 0; i < nc; i++) if (cands[i].a.layout == current) cur = i;
	if (cur >= 0 && cands[cur].a.nunassigned == 0) { *out = cands[cur].a; return; }
	int cov = -1;
	for (int i = 0; i < nc; i++) {
		if (cands[i].a.nunassigned != 0) continue;
		if (cov < 0 || cands[i].empty < cands[cov].empty
		    || (cands[i].empty == cands[cov].empty && cands[i].score > cands[cov].score)
		    || (cands[i].empty == cands[cov].empty && cands[i].score == cands[cov].score
		        && rank_of(cands[i].a.layout, current) < rank_of(cands[cov].a.layout, current)))
			cov = i;
	}
	*out = cov >= 0 ? cands[cov].a : cands[cur >= 0 ? cur : 0].a;
}

bool rec_suggest_layout_for_roles(const SpeakerRole *roles, int n, int current, int *layout_out) {
	ImportItem items[MAX_ITEMS];
	if (n > MAX_ITEMS) n = MAX_ITEMS;
	for (int i = 0; i < n; i++) {
		memset(&items[i], 0, sizeof items[i]);
		items[i].match.role = roles[i];
		snprintf(items[i].match.token, sizeof items[i].match.token, "%s", kRoleName[roles[i]]);
		items[i].path = (char *) kRoleName[roles[i]];
	}
	ChannelAssignment a;
	rec_assign(items, n, current, true, &a);
	if (a.perfect) { *layout_out = a.layout; return true; }
	return false;
}

int rec_roles_from_mask(uint32_t mask, int channels, SpeakerRole *out, int cap) {
	static const int map[15] = {SR_L, SR_R, SR_C, SR_LFE, SR_BackL, SR_BackR, SR_WideL, SR_WideR, SR_BackC, SR_SideL, SR_SideR, SR_Top, SR_HeightL, SR_HeightC, SR_HeightR};
	int n = 0;
	for (int i = 0; i < 18 && n < channels && n < cap; i++) {
		if (!(mask & (1u << i)) || i >= 15) continue;
		out[n++] = (SpeakerRole) map[i];
	}
	if (n == channels) return n;
	n = 0;
	switch (channels) {
	case 1: out[n++] = SR_C; break;
	case 2: out[n++] = SR_L; out[n++] = SR_R; break;
	case 3: out[n++] = SR_L; out[n++] = SR_R; out[n++] = SR_C; break;
	case 6: out[n++] = SR_L; out[n++] = SR_R; out[n++] = SR_C; out[n++] = SR_LFE; out[n++] = SR_BackL; out[n++] = SR_BackR; break;
	case 7: out[n++] = SR_L; out[n++] = SR_R; out[n++] = SR_C; out[n++] = SR_LFE; out[n++] = SR_BackL; out[n++] = SR_BackR; out[n++] = SR_BackC; break;
	case 8: out[n++] = SR_L; out[n++] = SR_R; out[n++] = SR_C; out[n++] = SR_LFE; out[n++] = SR_BackL; out[n++] = SR_BackR; out[n++] = SR_SideL; out[n++] = SR_SideR; break;
	}
	return n;
}

void rec_describe_aliases(const char *label, char *buf, size_t cap) {
	const LabelRole *lr = label_roles(label);
	if (!lr) { snprintf(buf, cap, "%s", label); return; }
	Sb s; sb_init(&s);
	sb_puts(&s, label);
	const char *seen[64];
	int ns = 0;
	seen[ns++] = label;
	for (int k = 0; k < lr->n; k++) {
		for (int i = 0; i < NALIAS; i++) {
			if (kAlias[i].role != lr->roles[k]) continue;
			for (int a = 0; a < 16 && kAlias[i].aliases[a]; a++) {
				bool dup = false;
				for (int d = 0; d < ns; d++) if (_stricmp(seen[d], kAlias[i].aliases[a]) == 0) dup = true;
				if (dup || ns >= 64) continue;
				seen[ns++] = kAlias[i].aliases[a];
				sb_puts(&s, " / ");
				sb_puts(&s, kAlias[i].aliases[a]);
			}
			break;
		}
	}
	snprintf(buf, cap, "%s", sb_str(&s));
	sb_free(&s);
}
