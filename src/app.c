#include "app.h"
#include "appicon.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <winhttp.h>

Ctx G;

/* ========================================================= 基础工具 ========================================================= */
const char *tf_get(const Model *m, int f) { return m->tf[f] ? m->tf[f] : ""; }
static void tf_set(Model *m, int f, const char *s) { sset(&m->tf[f], s); }

void post_str(int tag, const char *s) {
	if (!G.app) return;
	flux_app_poststring(G.app, xtk_msg(tag), s, (uint32_t) strlen(s));
}
static void post_str_i(int tag, int i, float f, bool b, const char *s) {
	if (!G.app) return;
	XtkMsg msg = xtk_msg_i(tag, i);
	msg.f = f;
	msg.b = b;
	flux_app_poststring(G.app, msg, s, (uint32_t) strlen(s));
}

void app_log(Model *m, const char *msg) {
	time_t t = time(NULL);
	struct tm tmv;
	localtime_s(&tmv, &t);
	sb_printf(&m->log, "[%02d:%02d:%02d] %s\r\n", tmv.tm_hour, tmv.tm_min, tmv.tm_sec, msg);
	{ static FILE *lf; static int lf_init; if (!lf_init) { lf_init = 1; const char *p = getenv("DTS_LOGFILE"); if (p && p[0]) lf = fopen(p, "ab"); } if (lf) { fprintf(lf, "[%02d:%02d:%02d] %s\n", tmv.tm_hour, tmv.tm_min, tmv.tm_sec, msg); fflush(lf); } }
	if (m->log.n > 400000) { memmove(m->log.p, m->log.p + 100000, m->log.n - 100000 + 1); m->log.n -= 100000; }
}
static void st_log(Model *m, const char *msg) {
	time_t t = time(NULL);
	struct tm tmv;
	localtime_s(&tmv, &t);
	sb_printf(&m->st_log, "[%02d:%02d:%02d] %s\r\n", tmv.tm_hour, tmv.tm_min, tmv.tm_sec, msg);
	{ static FILE *lf; static int lf_init; if (!lf_init) { lf_init = 1; const char *p = getenv("DTS_STLOGFILE"); if (p && p[0]) lf = fopen(p, "ab"); } if (lf) { fprintf(lf, "[%02d:%02d:%02d] %s\n", tmv.tm_hour, tmv.tm_min, tmv.tm_sec, msg); fflush(lf); } }
}
static void show_info(Model *m, const char *title, const char *text) {
	m->dialog = DLG_INFO;
	snprintf(m->dlg_title, sizeof m->dlg_title, "%s", title);
	sset(&m->dlg_text, text);
}

int cur_layout_id(const Model *m) { return kLayouts[m->sf[SF_LAYOUT]].id; }
int layout_channels(const Model *m, char out[][8]) { return layout_labels(&kLayouts[m->sf[SF_LAYOUT]], out, 12); }

/* ========================================================= 设置 ========================================================= */
static char *settings_path(void) {
	char *la = known_dir_local_appdata();
	char *d = path_join(la, "DTSHD.Encoder.C");
	mkdirs(d);
	char *p = path_join(d, "settings.ini");
	free(la); free(d);
	return p;
}
static char *lang_pref = NULL;

static void default_tool_dir(char *out, size_t cap) {
	char *e = exe_dir();
	const char *rel[] = {"Tool", "..\\Tool", "..\\..\\Tool", "DTS-HD_Tool", "..\\..\\..\\Tool", NULL};
	out[0] = 0;
	/* GUI exe placed directly inside the CLI toolset folder - the exe dir itself is the toolset */
	char *q0 = path_join(e, "DtsJobQueue.exe");
	if (path_exists(q0)) { snprintf(out, cap, "%s", e); free(q0); free(e); return; }
	free(q0);
	for (int i = 0; rel[i]; i++) {
		char *p = path_join(e, rel[i]);
		char *f = path_full(p);
		free(p);
		char *q = path_join(f, "DtsJobQueue.exe");
		bool ok = path_exists(q);
		free(q);
		if (ok) { snprintf(out, cap, "%s", f); free(f); free(e); return; }
		free(f);
	}
	char *p = path_join(e, "Tool");
	snprintf(out, cap, "%s", p);
	free(p); free(e);
}

void settings_load(Model *m) {
	m->bf[BF_MICA] = true; m->bf[BF_TIPS] = true; m->bf[BF_ANIM] = false; m->bf[BF_AUTOUPD] = true; m->bf[BF_AUTODETECT] = true;
	m->sf[SF_THEME] = 0;
	char saved[1024] = "";
	free(lang_pref); lang_pref = sdup("System");
	char *p = settings_path();
	char *txt = read_file(p, NULL);
	free(p);
	if (txt) {
		char *save = NULL;
		for (char *line = strtok_s(txt, "\r\n", &save); line; line = strtok_s(NULL, "\r\n", &save)) {
			char *eq = strchr(line, '=');
			if (!eq) continue;
			*eq = 0;
			const char *k = line, *v = eq + 1;
			if (!strcmp(k, "ToolDir")) snprintf(saved, sizeof saved, "%s", v);
			else if (!strcmp(k, "Theme")) m->sf[SF_THEME] = !strcmp(v, "Light") ? 1 : !strcmp(v, "Dark") ? 2 : 0;
			else if (!strcmp(k, "Mica")) m->bf[BF_MICA] = atoi(v) != 0;
			else if (!strcmp(k, "Language")) sset(&lang_pref, v);
			else if (!strcmp(k, "ShowToolTips")) m->bf[BF_TIPS] = atoi(v) != 0;
			else if (!strcmp(k, "PageTransition")) m->bf[BF_ANIM] = atoi(v) != 0;
			else if (!strcmp(k, "AutoCheckUpdate")) m->bf[BF_AUTOUPD] = atoi(v) != 0;
			else if (!strcmp(k, "AutoDetectLayout")) m->bf[BF_AUTODETECT] = atoi(v) != 0;
		}
		free(txt);
	}
	char def[1024];
	default_tool_dir(def, sizeof def);
	char *q = path_join(def, "DtsJobQueue.exe");
	bool def_ok = path_exists(q);
	free(q);
	snprintf(G.tool_dir, sizeof G.tool_dir, "%s", def_ok || !saved[0] ? def : saved);
	int lang = !strcmp(lang_pref, "zh-Hans") ? LANG_ZH : !strcmp(lang_pref, "en") ? LANG_EN : lang_detect_system();
	lang_set(lang);
	m->sf[SF_LANG] = lang;
	tf_set(m, TF_TOOLDIR, G.tool_dir);
}
void settings_save(Model *m) {
	Sb s; sb_init(&s);
	sb_printf(&s, "ToolDir=%s\r\n", G.tool_dir);
	sb_printf(&s, "Theme=%s\r\n", m->sf[SF_THEME] == 1 ? "Light" : m->sf[SF_THEME] == 2 ? "Dark" : "Default");
	sb_printf(&s, "Mica=%d\r\n", m->bf[BF_MICA]);
	sb_printf(&s, "Language=%s\r\n", lang_get() == LANG_EN ? "en" : "zh-Hans");
	sb_printf(&s, "ShowToolTips=%d\r\n", m->bf[BF_TIPS]);
	sb_printf(&s, "PageTransition=%d\r\n", m->bf[BF_ANIM]);
	sb_printf(&s, "AutoCheckUpdate=%d\r\n", m->bf[BF_AUTOUPD]);
	sb_printf(&s, "AutoDetectLayout=%d\r\n", m->bf[BF_AUTODETECT]);
	char *p = settings_path();
	write_file(p, s.p, s.n);
	free(p);
	sb_free(&s);
}

bool toolset_ready(void) {
	char *p = path_join(G.tool_dir, "DtsJobQueue.exe");
	bool ok = path_exists(p);
	free(p);
	return ok;
}
static bool tools_ready(void) {
	char *p = path_join(G.tool_dir, "DTSToolFramewrk.exe");
	bool ok = toolset_ready() && path_exists(p);
	free(p);
	return ok;
}

/* ========================================================= 默认值 ========================================================= */
static void init_encode_defaults(Model *m) {
	static const char *kPaFadeDef = "2.0";
	(void) kPaFadeDef;
	EncodeSettings d;
	es_defaults(&d);
	m->sf[SF_DEST] = 0; m->sf[SF_STREAM] = 0; m->sf[SF_ENCTYPE] = 0; m->sf[SF_RATE] = 1; m->sf[SF_BW] = 1; m->sf[SF_CORE] = 5;
	m->sf[SF_DIAL] = 0; m->sf[SF_FADE_DN] = 4; m->sf[SF_FADE_UP] = 4; m->sf[SF_FRAMERATE] = 0;
	m->sf[SF_RE_FPS] = 0; m->sf[SF_META_FPS] = 0;
	for (int i = TF_START; i <= TF_REF; i++) tf_set(m, i, "00:00:00:00");
	tf_set(m, TF_PRIMARY, "0.0");
	tf_set(m, TF_MONO_L, "INF"); tf_set(m, TF_MONO_R, "INF"); tf_set(m, TF_MONO_C, "0.0"); tf_set(m, TF_MONO_LS, "INF"); tf_set(m, TF_MONO_RS, "INF");
	for (int i = TF_AAF_UNI; i <= TF_AAF_LFE; i++) tf_set(m, i, "0");
	for (int i = TF_PAN_LF; i <= TF_PAN_RS; i++) tf_set(m, i, "0");
	tf_set(m, TF_AAF_FILE, ""); tf_set(m, TF_CSV, ""); tf_set(m, TF_PROGINFO, "");
	for (int i = 0; i < DM51_N; i++) tf_set(m, TF_D51 + i, d.d51[i]);
	for (int i = 0; i < DM20_N; i++) tf_set(m, TF_D20 + i, d.d20[i]);
	bool keep_auto = m->bf[BF_AUTODETECT];
	for (int i = BF_9624; i <= BF_EMBDMX; i++) m->bf[i] = false;
	m->bf[BF_ENTIRE] = true; m->bf[BF_WIDE] = true;
	m->bf[BF_AUTODETECT] = keep_auto;
}
static void apply_layout_downmix_defaults(Model *m) {
	bool xch = kLayouts[m->sf[SF_LAYOUT]].main_ch >= 6;
	m->bf[BF_USE51] = xch;
	m->bf[BF_USECUR] = xch;
}
static void clear_rows(Model *m) {
	for (int i = 0; i < 8; i++) {
		tf_set(m, TF_CH0 + i, "");
		strcpy(m->row[i].ch, "-"); strcpy(m->row[i].bw, "-"); strcpy(m->row[i].fs, "-"); strcpy(m->row[i].dur, "-");
		m->row[i].sec = 0; m->row[i].bits = m->row[i].rate = 0;
	}
}
static void clear_single(Model *m) {
	strcpy(m->single.ch, "-"); strcpy(m->single.bw, "-"); strcpy(m->single.fs, "-"); strcpy(m->single.dur, "-");
	m->single.sec = 0; m->single.bits = m->single.rate = 0; m->single_chcount = 0;
}

void model_init(Model *m) {
	memset(m, 0, sizeof *m);
	sb_init(&m->log); sb_init(&m->st_log);
	for (int i = 0; i < TF_COUNT; i++) m->tf[i] = sdup("");
	settings_load(m);
	m->bf[BF_TIPS] = true; m->bf[BF_ANIM] = true;
	init_encode_defaults(m);
	m->sf[SF_LAYOUT] = layout_index_by_id(CL_PA_71_LssRss_LsrRsr);
	apply_layout_downmix_defaults(m);
	clear_rows(m); clear_single(m);
	tf_set(m, TF_SPLIT_TC, "00:00:00:00");
	tf_set(m, TF_TRIM_S, "00:00:00:00"); tf_set(m, TF_TRIM_E, "00:00:00:00");
	tf_set(m, TF_SIL_HEAD, "00:00:00:00"); tf_set(m, TF_SIL_TAIL, "00:00:00:00"); tf_set(m, TF_SIL_NEW, "00:00:00:00");
	tf_set(m, TF_RE_START, "00:00:00:00"); tf_set(m, TF_META_START, "00:00:00:00"); tf_set(m, TF_META_DIAL, "-31");
	m->nrows_append = 1;
	for (int i = 0; i < APP_ROWS; i++) { tf_set(m, TF_APP + i * 3 + 1, "00:00:00:00"); tf_set(m, TF_APP + i * 3 + 2, "00:00:00:00"); }
	snprintf(m->progress_text, sizeof m->progress_text, "%s", lang_get() == LANG_EN ? "Ready" : "就绪");
	m->eng_state = 1;
	strcpy(m->op_status, "");
}

static bool fld_empty(const Model *m, int f) {
	for (const char *p = tf_get(m, f); *p; p++) if (*p != ' ' && *p != '\t') return false;
	return true;
}

/* ========================================================= 时间码 ========================================================= */
static void fps_of(const char *fr, double *actual, int *nominal) {
	if (!strcmp(fr, "24")) { *actual = 24; *nominal = 24; }
	else if (!strcmp(fr, "25")) { *actual = 25; *nominal = 25; }
	else if (!strcmp(fr, "29.97") || !strcmp(fr, "29.97 Drop")) { *actual = 30000.0 / 1001.0; *nominal = 30; }
	else if (!strcmp(fr, "30") || !strcmp(fr, "30 Drop")) { *actual = 30; *nominal = 30; }
	else { *actual = 24000.0 / 1001.0; *nominal = 24; }
}
static void seconds_to_tc(double sec, const char *fr, char *out, size_t cap) {
	double a; int nom;
	fps_of(fr, &a, &nom);
	long long tf = (long long) floor(sec * a + 0.5);
	int ff = (int) (tf % nom);
	long long ts = tf / nom;
	snprintf(out, cap, "%02d:%02d:%02d:%02d", (int) (ts / 3600), (int) ((ts / 60) % 60), (int) (ts % 60), ff);
}
static void autofill_tc(Model *m) {
	double sec = m->single.sec;
	for (int i = 0; i < 8; i++) if (m->row[i].sec > sec) sec = m->row[i].sec;
	if (sec <= 0) return;
	char tc[24];
	seconds_to_tc(sec, kFrameRates[m->sf[SF_FRAMERATE]], tc, sizeof tc);
	tf_set(m, TF_END, tc);
	tf_set(m, TF_TO, tc);
}
static void sync_bits_rate(Model *m, int bits, int rate) {
	if (bits == 16 || bits == 24) m->sf[SF_BW] = bits == 16 ? 0 : 1;
	for (int i = 0; i < 6; i++) if (kSampleRates[i] == rate) m->sf[SF_RATE] = i;
}
static void fill_info(RowInfo *r, const WavInfo *w) {
	wav_fmt_ch(w, r->ch, sizeof r->ch); wav_fmt_bw(w, r->bw, sizeof r->bw); wav_fmt_fs(w, r->fs, sizeof r->fs); wav_fmt_dur(w, r->dur, sizeof r->dur);
	r->sec = w->seconds; r->bits = w->bits; r->rate = w->sample_rate;
}
static void row_path_changed(Model *m, int i) {
	char *path = trimmed_dup(tf_get(m, TF_CH0 + i));
	RowInfo *r = &m->row[i];
	WavInfo w;
	if (!path[0] || !path_exists(path)) {
		strcpy(r->ch, "-"); strcpy(r->bw, "-"); strcpy(r->fs, "-"); strcpy(r->dur, "-"); r->sec = 0; r->bits = r->rate = 0;
	} else if (!wav_read(path, &w)) {
		strcpy(r->ch, "?"); strcpy(r->bw, "?"); strcpy(r->fs, "?"); strcpy(r->dur, "?"); r->sec = 0; r->bits = r->rate = 0;
	} else { fill_info(r, &w); sync_bits_rate(m, w.bits, w.sample_rate); }
	free(path);
	autofill_tc(m);
}
static void set_layout(Model *m, int id, bool log);
static void single_changed(Model *m) {
	char *path = trimmed_dup(tf_get(m, TF_SINGLE));
	clear_single(m);
	WavInfo w;
	if (path[0] && path_exists(path)) {
		if (!wav_read(path, &w)) { strcpy(m->single.ch, "?"); strcpy(m->single.bw, "?"); strcpy(m->single.fs, "?"); strcpy(m->single.dur, "?"); }
		else {
			fill_info(&m->single, &w);
			m->single_chcount = w.channels;
			char lab[12][8];
			if (m->bf[BF_AUTODETECT] && w.channels > 0 && w.channels != layout_channels(m, lab)) {
				SpeakerRole roles[16];
				int n = rec_roles_from_mask(w.channel_mask, w.channels, roles, 16);
				int lay;
				if (n == w.channels && rec_suggest_layout_for_roles(roles, n, cur_layout_id(m), &lay) && lay != cur_layout_id(m)) set_layout(m, lay, true);
			}
			sync_bits_rate(m, w.bits, w.sample_rate);
		}
	}
	free(path);
	autofill_tc(m);
}
static void set_layout(Model *m, int id, bool log) {
	int idx = layout_index_by_id(id);
	if (idx == m->sf[SF_LAYOUT]) return;
	m->sf[SF_LAYOUT] = idx;
	clear_rows(m);
	apply_layout_downmix_defaults(m);
	if (log) {
		char b[300];
		snprintf(b, sizeof b, "%s", LF("Lang.Log.LayoutAuto", (char*)kLayouts[idx].display, 0,0,0,0,0,0,0));
		app_log(m, b);
	}
}

/* ========================================================= 导入 ========================================================= */
static void import_channel_files(Model *m, char **files, int nf, const char *preferred) {
	ImportItem rec[MAX_ITEMS];
	int nrec = 0;
	char *unknown[MAX_ITEMS * 2];
	int nunk = 0;
	if (nf == 1) {
		nrec = rec_find_siblings(files[0], rec, MAX_ITEMS);
		if (nrec == 0) unknown[nunk++] = sdup(files[0]);
	} else {
		bool seen[SR_COUNT] = {0};
		for (int i = 0; i < nf && nrec < MAX_ITEMS; i++) {
			ChannelMatch mt;
			if (rec_detect(files[i], &mt) && !seen[mt.role]) {
				seen[mt.role] = true;
				rec[nrec].match = mt; rec[nrec].path = sdup(files[i]); nrec++;
			} else if (nunk < MAX_ITEMS * 2) unknown[nunk++] = sdup(files[i]);
		}
	}
	ChannelAssignment as;
	rec_assign(rec, nrec, cur_layout_id(m), m->bf[BF_AUTODETECT], &as);
	if (as.layout != cur_layout_id(m)) set_layout(m, as.layout, true);
	char labels[12][8];
	int nl = layout_channels(m, labels);
	for (int a = 0; a < as.nlabel; a++)
		for (int i = 0; i < nl; i++)
			if (!strcmp(labels[i], as.label[a])) { tf_set(m, TF_CH0 + i, as.path[a]); row_path_changed(m, i); }
	for (int u = 0; u < as.nunassigned && nunk < MAX_ITEMS * 2; u++) unknown[nunk++] = sdup(as.unassigned[u]);
	for (int i = 0; i < nunk; i++) for (int j = i + 1; j < nunk; j++) if (natural_cmp(unknown[i], unknown[j]) > 0) { char *t = unknown[i]; unknown[i] = unknown[j]; unknown[j] = t; }
	if (nunk == 1 && preferred && nf == 1) {
		for (int i = 0; i < nl; i++) if (!strcmp(labels[i], preferred)) { tf_set(m, TF_CH0 + i, unknown[0]); row_path_changed(m, i); free(unknown[0]); nunk = 0; }
	}
	int idx = 0;
	for (int k = 0; k < nunk; k++) {
		while (idx < nl && tf_get(m, TF_CH0 + idx)[0]) idx++;
		if (idx >= nl) break;
		tf_set(m, TF_CH0 + idx, unknown[k]); row_path_changed(m, idx); idx++;
	}
	for (int k = 0; k < nunk; k++) free(unknown[k]);
	if (as.nlabel > 0) {
		Sb d; sb_init(&d);
		for (int i = 0; i < nl; i++)
			for (int a = 0; a < as.nlabel; a++)
				if (!strcmp(labels[i], as.label[a])) { if (d.n) sb_puts(&d, ", "); sb_printf(&d, "%s←%s", as.label[a], path_filename(as.path[a])); }
		char b[1200], nb[16];
		snprintf(nb, sizeof nb, "%d", as.nlabel);
		snprintf(b, sizeof b, "%s", LF("Lang.Log.ChannelsRecognized", nb, sb_str(&d), 0, 0, 0, 0, 0, 0));
		app_log(m, b);
		sb_free(&d);
	}
	Sb miss; sb_init(&miss);
	int empty = 0;
	for (int i = 0; i < nl; i++) if (!tf_get(m, TF_CH0 + i)[0]) { if (empty++) sb_puts(&miss, ", "); sb_puts(&miss, labels[i]); }
	if (empty) { char b[600], nb[16]; snprintf(nb, sizeof nb, "%d", empty); snprintf(b, sizeof b, "%s", LF("Lang.Log.ChannelsMissing", nb, sb_str(&miss), 0, 0, 0, 0, 0, 0)); app_log(m, b); }
	sb_free(&miss);
	for (int i = 0; i < nrec; i++) free(rec[i].path);
}

static void import_files(Model *m, char **files, int nf) {
	char *list[64];
	int n = 0;
	for (int i = 0; i < nf && n < 64; i++) if (!dir_exists(files[i])) list[n++] = files[i];
	if (!n) return;
	char b[200];
	{ char nb[16]; snprintf(nb, sizeof nb, "%d", n); snprintf(b, sizeof b, "%s", LF("Lang.Log.Dropped", nb, 0, 0, 0, 0, 0, 0, 0)); }
	app_log(m, b);
	if (n == 1) {
		ChannelMatch mt;
		bool has = rec_detect(list[0], &mt);
		WavInfo w;
		int ch = wav_read(list[0], &w) ? w.channels : 0;
		if (ch > 1 && (!has || m->bf[BF_SINGLE])) {
			if (!m->bf[BF_SINGLE]) { m->bf[BF_SINGLE] = true; app_log(m, L("Lang.Log.SwitchSingle")); }
			tf_set(m, TF_SINGLE, list[0]); single_changed(m);
			return;
		}
		if (m->bf[BF_SINGLE] && !has) { tf_set(m, TF_SINGLE, list[0]); single_changed(m); return; }
	}
	if (m->bf[BF_SINGLE]) { m->bf[BF_SINGLE] = false; app_log(m, L("Lang.Log.SwitchSplit")); }
	import_channel_files(m, list, n, NULL);
}

/* ========================================================= EncodeSettings 组装 ========================================================= */
static void copy_s(char *dst, size_t cap, const char *src) { snprintf(dst, cap, "%s", src); }

static void build_settings(Model *m, EncodeSettings *s) {
	es_defaults(s);
	int lid = cur_layout_id(m);
	const LayoutInfo *li = layout_by_id(lid);
	s->layout = lid;
	s->sample_rate = s->core_sample_rate = kSampleRates[m->sf[SF_RATE]];
	s->bit_width = s->core_bit_width = kBitWidths[m->sf[SF_BW]];
	copy_s(s->frame_rate, sizeof s->frame_rate, kFrameRates[m->sf[SF_FRAMERATE]]);
	s->use_lfe = li->lfe;
	s->use9624 = m->bf[BF_9624]; s->atten_rear = m->bf[BF_ATTEN]; s->es_phase = m->bf[BF_ESPHASE]; s->premixed = m->bf[BF_PREMIX];
	s->use_dialnorm = true;
	s->dialnorm = -31 + m->sf[SF_DIAL];
	s->encode_entire = m->bf[BF_ENTIRE];
	copy_s(s->tc_start, 16, tf_get(m, TF_START)); copy_s(s->tc_end, 16, tf_get(m, TF_END));
	copy_s(s->tc_from, 16, tf_get(m, TF_FROM)); copy_s(s->tc_to, 16, tf_get(m, TF_TO));
	s->use_ref_tc = m->bf[BF_USEREF];
	copy_s(s->tc_ref, 16, tf_get(m, TF_REF));
	int et = m->sf[SF_ENCTYPE];
	s->is_lossless = et == 0 || et == 1;
	s->is_lbr = et == 3;
	s->bit_rate = kCoreBitRates[m->sf[SF_CORE]];
	copy_s(s->residual, sizeof s->residual, s->is_lossless ? "-r1" : "");
	switch (m->sf[SF_DEST]) {
	case 0: s->dest_format = DF_BD; s->mt_bd = true; strcpy(s->file_type, ".dtshd"); break;
	case 1: s->dest_format = DF_BD_SECONDARY; s->mt_bd_secondary = true; s->mt_bd = false; strcpy(s->file_type, ".dtshd"); break;
	case 2: s->dest_format = DF_DVD; s->mt_dvd = true; s->mt_bd = false; strcpy(s->file_type, ".cpt"); break;
	case 3: s->dest_format = DF_CD; s->mt_cd = true; s->mt_bd = false; strcpy(s->file_type, ".wav"); break;
	case 4: s->dest_format = DF_DECE; s->is_dece = true; s->mt_bd = false; strcpy(s->file_type, ".dtshd"); break;
	}
	s->use_pa_atten = m->bf[BF_USEPA];
	copy_s(s->pa_primary, 16, tf_get(m, TF_PRIMARY));
	copy_s(s->pa_fade_down, 16, kPaFades[m->sf[SF_FADE_DN]]); copy_s(s->pa_fade_up, 16, kPaFades[m->sf[SF_FADE_UP]]);
	copy_s(s->mono_l, 16, tf_get(m, TF_MONO_L)); copy_s(s->mono_r, 16, tf_get(m, TF_MONO_R)); copy_s(s->mono_c, 16, tf_get(m, TF_MONO_C));
	copy_s(s->mono_ls, 16, tf_get(m, TF_MONO_LS)); copy_s(s->mono_rs, 16, tf_get(m, TF_MONO_RS));
	s->use_aaf = s->using_aaf = m->bf[BF_AAF];
	copy_s(s->aaf_file, sizeof s->aaf_file, tf_get(m, TF_AAF_FILE));
	s->aaf_independent = m->bf[BF_AAFINDEP];
	copy_s(s->aaf_unison, 16, tf_get(m, TF_AAF_UNI)); copy_s(s->aaf_lf, 16, tf_get(m, TF_AAF_LF)); copy_s(s->aaf_rf, 16, tf_get(m, TF_AAF_RF));
	copy_s(s->aaf_c, 16, tf_get(m, TF_AAF_C)); copy_s(s->aaf_ls, 16, tf_get(m, TF_AAF_LS)); copy_s(s->aaf_rs, 16, tf_get(m, TF_AAF_RS));
	copy_s(s->aaf_lfe, 16, tf_get(m, TF_AAF_LFE));
	s->aaf_pan_enabled = s->aaf_pan_active = m->bf[BF_AAFPAN];
	copy_s(s->pan_lf, 16, tf_get(m, TF_PAN_LF)); copy_s(s->pan_rf, 16, tf_get(m, TF_PAN_RF)); copy_s(s->pan_c, 16, tf_get(m, TF_PAN_C));
	copy_s(s->pan_ls, 16, tf_get(m, TF_PAN_LS)); copy_s(s->pan_rs, 16, tf_get(m, TF_PAN_RS));
	s->seamless_single = m->bf[BF_SEAMSINGLE]; s->seamless_csv = m->bf[BF_SEAMCSV];
	copy_s(s->csv_file, sizeof s->csv_file, tf_get(m, TF_CSV));
	s->express_dialog = m->bf[BF_EXPRESS]; s->wide_remap = m->bf[BF_WIDE];
	copy_s(s->program_info, sizeof s->program_info, tf_get(m, TF_PROGINFO));
	bool xch = li->main_ch >= 6;
	s->dmx20 = m->bf[BF_USE20]; s->dmx_ltrt = m->bf[BF_LTRT]; s->saturation = m->bf[BF_SATUR]; s->embedded_dmx = m->bf[BF_EMBDMX];
	s->dmx51 = xch || m->bf[BF_USE51];
	s->use_current = xch || m->bf[BF_USECUR];
	s->legacy_matrix = m->bf[BF_LEGACY];
	for (int i = 0; i < DM20_N; i++) copy_s(s->d20[i], 16, tf_get(m, TF_D20 + i));
	for (int i = 0; i < DM51_N; i++) copy_s(s->d51[i], 16, tf_get(m, TF_D51 + i));
	/* 输入 */
	s->ninput = 0;
	if (m->bf[BF_SINGLE]) {
		char *p = trimmed_dup(tf_get(m, TF_SINGLE));
		if (p[0]) {
			snprintf(s->input_order, sizeof s->input_order, "\"%s\"", p);
			strcpy(s->input_label[0], "*"); copy_s(s->input_path[0], sizeof s->input_path[0], p); s->ninput = 1;
		}
		free(p);
	} else {
		char order[12][8], labels[12][8];
		int no = layout_cfg_order(li, order, 12);
		int nl = layout_labels(li, labels, 12);
		Sb b; sb_init(&b);
		for (int o = 0; o < no; o++)
			for (int i = 0; i < nl; i++)
				if (!strcmp(order[o], labels[i])) {
					char *p = trimmed_dup(tf_get(m, TF_CH0 + i));
					if (p[0]) { if (b.n) sb_putc(&b, ' '); sb_printf(&b, "\"%s\"", p); }
					free(p);
				}
		copy_s(s->input_order, sizeof s->input_order, sb_str(&b));
		sb_free(&b);
		for (int i = 0; i < nl && s->ninput < 10; i++) {
			char *p = trimmed_dup(tf_get(m, TF_CH0 + i));
			if (p[0]) { copy_s(s->input_label[s->ninput], 8, labels[i]); copy_s(s->input_path[s->ninput], sizeof s->input_path[0], p); s->ninput++; }
			free(p);
		}
	}
	/* 输出 */
	char *out = trimmed_dup(tf_get(m, TF_OUTPUT));
	if (out[0]) {
		char *full = path_full(out);
		char *dir = path_dirname(full);
		if (dir[0]) snprintf(s->save_dir, sizeof s->save_dir, "%s\\", dir);
		char *stem = path_stem(full);
		copy_s(s->save_name, sizeof s->save_name, stem);
		const char *ext = path_ext(full);
		if (ext[0]) copy_s(s->file_type, sizeof s->file_type, ext);
		free(full); free(dir); free(stem);
	} else s->save_name[0] = 0;
	free(out);
}

void encode_cfg_text(Model *m, char **out) {
	EncodeSettings *s = (EncodeSettings *) malloc(sizeof *s);
	build_settings(m, s);
	*out = cfg_build(s);
	free(s);
}

/* ========================================================= 设置档（key=value） ========================================================= */
static char *profile_default_path(void) {
	char *la = known_dir_local_appdata();
	char *d = path_join(la, "DTSHD.Encoder.C");
	mkdirs(d);
	char *p = path_join(d, "profile.dtsprof");
	free(la); free(d);
	return p;
}
static bool profile_field_ok(int f) { return !(f == TF_SINGLE || f == TF_OUTPUT || (f >= TF_CH0 && f <= TF_CH7) || (f >= TF_INFO_FILE && f < TF_D51) || f >= TF_APP); }
static bool profile_save(Model *m, const char *path) {
	Sb s; sb_init(&s);
	sb_printf(&s, "layout=%d\r\n", cur_layout_id(m));
	for (int i = 0; i < SF_COUNT; i++) if (i <= SF_LAYOUT) sb_printf(&s, "sf.%d=%d\r\n", i, m->sf[i]);
	for (int i = BF_9624; i <= BF_EMBDMX; i++) sb_printf(&s, "bf.%d=%d\r\n", i, m->bf[i]);
	for (int i = 0; i < TF_COUNT; i++) {
		if (!profile_field_ok(i) || (i >= TF_D51 && i >= TF_APP)) continue;
		char *v = sdup(tf_get(m, i));
		for (char *c = v; *c; c++) if (*c == '\r' || *c == '\n') *c = ' ';
		sb_printf(&s, "tf.%d=%s\r\n", i, v);
		free(v);
	}
	bool ok = write_file(path, s.p, s.n);
	sb_free(&s);
	return ok;
}
static bool profile_load(Model *m, const char *path) {
	char *txt = read_file(path, NULL);
	if (!txt) return false;
	char *save = NULL;
	for (char *line = strtok_s(txt, "\r\n", &save); line; line = strtok_s(NULL, "\r\n", &save)) {
		char *eq = strchr(line, '=');
		if (!eq) continue;
		*eq = 0;
		const char *k = line, *v = eq + 1;
		int n;
		if (!strcmp(k, "layout")) { int id = atoi(v); if (id >= 1 && id <= 31 && id != cur_layout_id(m)) { m->sf[SF_LAYOUT] = layout_index_by_id(id); clear_rows(m); } }
		else if (sscanf(k, "sf.%d", &n) == 1 && n >= 0 && n <= SF_LAYOUT && n != SF_LAYOUT) m->sf[n] = atoi(v);
		else if (sscanf(k, "bf.%d", &n) == 1 && n >= BF_9624 && n <= BF_EMBDMX) m->bf[n] = atoi(v) != 0;
		else if (sscanf(k, "tf.%d", &n) == 1 && n >= 0 && n < TF_COUNT && profile_field_ok(n)) tf_set(m, n, v);
	}
	free(txt);
	return true;
}

/* ========================================================= 引擎回调 ========================================================= */
static void on_enc_payload(void *ud, const char *p) {
	(void) ud;
	jq_on_response(&G.q, p);
	static int last_pct = -1;
	char b[256];
	switch (p[0]) {
	case 'C': snprintf(b, sizeof b, "<< 引擎授权码: %s", p[1] ? p + 2 : "(空)"); post_str(MSG_LOG, b); post_str(MSG_ENG_STATE, ""); break;
	case 'J': snprintf(b, sizeof b, "<< [J] 编码开始 %s", strlen(p) > 9 ? p + 9 : ""); post_str(MSG_LOG, b); break;
	case 'P': post_str(MSG_LOG, "<< [P] PBR 分析"); break;
	case 'D': {
		int pct = strlen(p) >= 12 ? atoi(p + 9) : -1;
		if (pct >= 0 && pct % 10 == 0 && pct != last_pct) { last_pct = pct; snprintf(b, sizeof b, "<< [D] %d%%", pct); post_str(MSG_LOG, b); }
		break;
	}
	case 'X': last_pct = -1; snprintf(b, sizeof b, "<< [X] 引擎报告结束 %s", strlen(p) > 9 ? p + 9 : ""); post_str(MSG_LOG, b); break;
	default: break;
	}
}
static void on_enc_diag(void *ud, const char *t) { (void) ud; post_str(MSG_LOG, t); }
static void on_enc_state(void *ud, bool c) {
	(void) ud;
	if (!c) jq_fail_active(&G.q, "DtsJobQueue 引擎连接已断开（引擎进程可能已退出或崩溃），编码未完成。");
	post_str(MSG_ENG_STATE, "");
}
static void on_tool_payload(void *ud, const char *p) { (void) ud; post_str(MSG_TOOL_FRAME, p); }
static void on_tool_state(void *ud, bool c) { (void) ud; (void) c; post_str(MSG_ENG_STATE, ""); }
static void on_jobs_changed(void *ud) { (void) ud; post_str(MSG_JOBS_CHANGED, ""); }

static void refresh_engine_state(Model *m) {
	bool ready = toolset_ready();
	if (!ready) { m->eng_state = 0; snprintf(m->eng_text, sizeof m->eng_text, "%s", L("Lang.Eng.NotReady")); }
	else if (host_connected(&G.enc)) {
		m->eng_state = 2;
		const char *lvl = host_is_authorized(&G.enc) ? (host_is_master(&G.enc) ? "Master Audio Suite" : "Surround Audio Suite") : "DTS-HD";
		snprintf(m->eng_text, sizeof m->eng_text, "%s", LF("Lang.Eng.Connected", lvl, 0, 0, 0, 0, 0, 0, 0));
	} else { m->eng_state = 1; snprintf(m->eng_text, sizeof m->eng_text, "%s", L("Lang.Eng.Connecting")); }
	if (!tools_ready()) m->tools_state = 0;
	else m->tools_state = host_connected(&G.tools) ? 2 : 1;
	for (int i = 0; i < 5; i++) {
		static const char *names[5] = {"DtsJobQueue.exe", "DTSToolFramewrk.exe", "MAS-SAS_Authorizer.exe", "DTSHDVerify.exe", "AAFCOAPI.dll"};
		char *p = path_join(G.tool_dir, names[i]);
		m->file_ok[i] = path_exists(p);
		free(p);
	}
	m->tool_ok = toolset_ready();
}

static void engines_init(Model *m) {
	host_init(&G.enc, G.tool_dir, "DtsJobQueue.exe", 4444);
	G.enc.on_payload = on_enc_payload; G.enc.on_diag = on_enc_diag; G.enc.on_state = on_enc_state;
	host_init(&G.tools, G.tool_dir, "DTSToolFramewrk.exe", 4442);
	G.tools.on_payload = on_tool_payload; G.tools.on_state = on_tool_state;
	refresh_engine_state(m);
	if (toolset_ready()) { host_ensure_connected_async(&G.enc); host_ensure_connected_async(&G.tools); }
}

/* ========================================================= 编码工作线程 ========================================================= */
typedef struct EncArgs {
	EncodeSettings s;
	bool   single;
	char   single_path[1024];
	int    layout;
	double total_sec;
	int    channels;
	int64_t input_bytes;
	char   tool_dir[1024];
} EncArgs;

static void post_prog(int state, float pct, bool indet, const char *text) { post_str_i(MSG_ENC_PROGRESS, state, pct, indet, text); }

static void fmt_hms(double sec, char *b, size_t cap) {
	if (sec < 0 || sec != sec || sec > 1e9) { snprintf(b, cap, "--:--"); return; }
	int t = (int) sec;
	if (t >= 3600) snprintf(b, cap, "%d:%02d:%02d", t / 3600, (t / 60) % 60, t % 60); else snprintf(b, cap, "%02d:%02d", t / 60, t % 60);
}
static bool ask_confirm(const char *title, const char *text) {
	char *b = (char *) malloc(strlen(title) + strlen(text) + 2);
	sprintf(b, "%s\n%s", title, text);
	ResetEvent(G.confirm_evt);
	post_str(MSG_CONFIRM_ASK, b);
	free(b);
	WaitForSingleObject(G.confirm_evt, INFINITE);
	return G.confirm_result != 0;
}
static void remap_cb(void *ud, int pct) { (void) ud; char b[64]; snprintf(b, sizeof b, "① 声道重排中… %d%%", pct); post_prog(PS_WORKING, (float) pct, false, b); }

static char *read_text_ansi(const char *path) {
	size_t n;
	char *t = read_file(path, &n);
	if (!t) return NULL;
	char *u = ansi2u(t, n);
	free(t);
	return u;
}

static DWORD WINAPI encode_worker(void *arg) {
	EncArgs *a = (EncArgs *) arg;
	EncodeSettings *s = &a->s;
	char *remap_tmp = NULL;
	char b[2048];
	InterlockedExchange(&G.encoding, 1);
	/* ① 单文件重排 */
	if (a->single && path_exists(a->single_path)) {
		post_prog(PS_WORKING, 0, true, "① 正在分析 WAV 声道顺序...");
		char err[256];
		if (wav_needs_remap(a->single_path, a->layout)) {
			char *tmp = wav_remap_to_temp(a->single_path, a->layout, remap_cb, NULL, err, sizeof err);
			if (tmp) {
				remap_tmp = tmp;
				snprintf(s->input_order, sizeof s->input_order, "\"%s\"", tmp);
				for (int i = 0; i < s->ninput; i++) if (!strcmp(s->input_label[i], "*")) snprintf(s->input_path[i], sizeof s->input_path[i], "%s", tmp);
				post_str(MSG_LOG, "声道重排完成（已去掉 dwChannelMask）");
			} else if (err[0]) { snprintf(b, sizeof b, "声道重排失败: %s（将使用原文件，可能出现声道错位）", err); post_str(MSG_LOG, b); }
		} else post_str(MSG_LOG, "无需重排（声道顺序已匹配 cfg 或非多声道 WAV）");
		post_prog(PS_IDLE, 0, false, "就绪");
	}
	/* 磁盘空间预检（需求≈输入总大小×0.8） */
	{
		int64_t required = a->input_bytes / 10 * 8, freeb = -1;
		char *dir = path_full(s->save_dir[0] ? s->save_dir : ".");
		wchar_t *wd = u2w(dir);
		ULARGE_INTEGER fb;
		if (GetDiskFreeSpaceExW(wd, &fb, NULL, NULL)) freeb = (int64_t) fb.QuadPart;
		free(wd); free(dir);
		if (freeb < 0) {
			if (!ask_confirm("无法确定可用存储空间", "无法读取目标卷的可用空间，是否仍要继续？")) { post_str(MSG_LOG, "已取消（存储空间不足）。"); goto finish; }
		} else if (freeb <= required) {
			snprintf(b, sizeof b, "目标卷可用 %.2f GB，预计约需 %.2f GB。空间可能不足，是否继续编码？", freeb / 1073741824.0, required / 1073741824.0);
			if (!ask_confirm("存储空间可能不足", b)) { post_str(MSG_LOG, "已取消（存储空间不足）。"); goto finish; }
		}
	}
	post_str(MSG_LOG, "正在连接引擎…");
	if (!host_ensure_connected(&G.enc)) {
		post_str(MSG_LOG, "无法连接 DtsJobQueue 引擎。请检查：");
		post_str(MSG_LOG, "  1. Tool 目录下是否有 DtsJobQueue.exe");
		post_str(MSG_LOG, "  2. 手动双击 DtsJobQueue.exe 看是否能运行（可能缺少 VC++ 运行库）");
		post_str(MSG_LOG, "  3. 端口 4444 是否被占用（任务管理器关闭残留 DtsJobQueue 进程）");
		post_prog(PS_ERROR, 0, false, "✗ 无法连接引擎");
		goto finish;
	}
	post_str(MSG_LOG, "引擎已连接，正在提交编码任务…");
	char output_path[1700], log_path[1800];
	snprintf(output_path, sizeof output_path, "%s%s%s", s->save_dir, s->save_name, s->file_type);
	snprintf(log_path, sizeof log_path, "%s_log.txt", output_path);
	double est_bytes = 0;
	if (a->total_sec > 0) {
		double pcm = a->channels * (double) s->sample_rate * (s->bit_width / 8.0);
		double bps = !s->is_lossless ? s->bit_rate * 1000.0 / 8.0 : pcm * 0.62;
		est_bytes = a->total_sec * bps;
	}
	if (s->save_dir[0] && !mkdirs(s->save_dir)) { post_str_i(MSG_ENC_ERROR, 0, 0, false, "无法编码\n无法创建输出目录。"); post_prog(PS_ERROR, 0, false, "✗ 无法创建输出目录"); goto finish; }
	{ wchar_t *w = u2w(log_path); DeleteFileW(w); free(w); }
	FILETIME baseline = {0};
	bool had_out = false;
	{
		wchar_t *w = u2w(output_path);
		WIN32_FILE_ATTRIBUTE_DATA d;
		if (GetFileAttributesExW(w, GetFileExInfoStandard, &d)) { baseline = d.ftLastWriteTime; had_out = true; }
		free(w);
	}
	char err[1500];
	int handle = jq_submit(&G.q, &G.enc, s, false, err, sizeof err);
	if (handle < 0) {
		post_str(MSG_LOG, err);
		post_str_i(MSG_ENC_ERROR, 0, 0, false, err);
		post_prog(PS_ERROR, 0, false, "✗ 提交失败");
		goto finish;
	}
	jq_set_output(&G.q, handle, output_path, log_path);
	snprintf(b, sizeof b, ">> 开始编码 #%d: %s（提交至引擎）", handle, s->save_name);
	post_str(MSG_LOG, b);
	snprintf(b, sizeof b, "   引擎命令: %s", jq_last_command(&G.q));
	post_str(MSG_LOG, b);
	post_str_i(MSG_ENC_PROGRESS, PS_WORKING, 0, true, "② 编码中…");
	InterlockedExchange(&G.aborted, 0);

	/* 监视（MonitorJobAsync） */
	double start = now_ms(), last_activity = now_ms();
	int64_t last_size = -1;
	long last_log = -1;
	int stable = 0, gone = 0, tick = 0, maxpct = 0;
	bool warned = false;
	for (;;) {
		Sleep(1000);
		tick++;
		if (G.aborted) {
			jq_set_status(&G.q, handle, 0, "已停止");
			post_prog(PS_IDLE, 0, false, "✗ 已停止编码");
			break;
		}
		int64_t size = 0;
		{
			wchar_t *w = u2w(output_path);
			WIN32_FILE_ATTRIBUTE_DATA d;
			if (GetFileAttributesExW(w, GetFileExInfoStandard, &d) && (!had_out || CompareFileTime(&d.ftLastWriteTime, &baseline) != 0))
				size = ((int64_t) d.nFileSizeHigh << 32) | d.nFileSizeLow;
			free(w);
		}
		char *logtxt = read_text_ansi(log_path);
		bool log_exists = logtxt != NULL;
		if (!logtxt) logtxt = sdup("");
		{ char *t = strtrim(logtxt); memmove(logtxt, t, strlen(t) + 1); }
		double now = now_ms();
		if (size != last_size) { last_size = size; stable = 0; last_activity = now; } else stable++;
		if ((long) strlen(logtxt) != last_log) { last_log = (long) strlen(logtxt); last_activity = now; }
		EncodeJob job;
		jq_get(&G.q, handle, &job);
		if (job.last_frame_ms > last_activity) last_activity = job.last_frame_ms;
		bool frames_seen = job.last_frame_ms > 0;
		if (tick % 3 == 0 && !job.is_final) {
			bool alive = host_connected(&G.enc);
			gone = alive ? 0 : gone + 1;
		}
		bool log_ok = _stricmp(logtxt, "") != 0 && strstr(logtxt, "completed successfully") != NULL;
		if (!log_ok) { char *lc = sdup(logtxt); for (char *c = lc; *c; c++) *c = (char) tolower((unsigned char) *c); log_ok = strstr(lc, "completed successfully") != NULL; free(lc); }
		bool log_err = false;
		if (!log_ok) { char *lc = sdup(logtxt); for (char *c = lc; *c; c++) *c = (char) tolower((unsigned char) *c); log_err = strstr(lc, "error") != NULL; free(lc); }
		char errmsg[1024] = "";
		bool ok = false, cancelled = false, has_err = false;
		if (job.is_final) {
			if (job.result_code == 0) ok = true;
			else if (job.result_code == 1) cancelled = true;
			else { has_err = true; snprintf(errmsg, sizeof errmsg, "%s", job.result_msg[0] ? job.result_msg : logtxt[0] ? logtxt : "引擎返回错误"); }
		} else if (log_ok) ok = true;
		else if (log_err) { has_err = true; snprintf(errmsg, sizeof errmsg, "%.1000s", logtxt); }
		else if (gone >= 2) { has_err = true; snprintf(errmsg, sizeof errmsg, "DtsJobQueue 引擎已退出或连接断开，编码未完成。"); }
		else if (!frames_seen && log_exists && logtxt[0] == 0 && size > 0 && stable >= 5) ok = true;
		else if (now - last_activity > 45.0 * 60000) { has_err = true; snprintf(errmsg, sizeof errmsg, "引擎超过 45 分钟没有任何响应，已停止监视。请查看日志 %s", log_path); }
		double elapsed = (now - start) / 1000.0;
		char mb[32], hms[32];
		snprintf(mb, sizeof mb, "%.1f", size / 1048576.0);
		fmt_hms(elapsed, hms, sizeof hms);
		if (ok || cancelled || has_err) {
			int warns = 0;
			for (const char *p = logtxt; (p = strstr(p, "aturation")); p++) warns++;
			if (has_err) {
				char *nl = strchr(errmsg, '\n');
				if (nl) *nl = 0;
				jq_set_status(&G.q, handle, 0, "错误");
				snprintf(b, sizeof b, "✗ 出错: %.150s", errmsg);
				post_prog(PS_ERROR, 0, false, b);
				snprintf(b, sizeof b, "<< 编码出错: %s", errmsg);
				post_str(MSG_LOG, b);
			} else if (cancelled) {
				jq_set_status(&G.q, handle, 0, "已取消");
				post_prog(PS_IDLE, 0, false, "✗ 已停止编码");
				post_str(MSG_LOG, "<< 引擎报告任务已取消");
			} else {
				snprintf(b, sizeof b, warns ? "完成 (%d 警告)" : "完成", warns);
				jq_set_status(&G.q, handle, 100, b);
				snprintf(b, sizeof b, "✓ 编码完成 · 耗时 %s · %s MB", hms, mb);
				if (warns) { char t[80]; snprintf(t, sizeof t, " · %d 个下混饱和警告", warns); strcat(b, t); }
				post_prog(PS_DONE, 100, false, b);
				snprintf(b, sizeof b, "<< 编码完成: %s（耗时 %s, %s MB）", output_path, hms, mb);
				post_str(MSG_LOG, b);
				if (strncmp(logtxt, "****", 4) != 0) {
					char *hdr = log_build_header(s, a->tool_dir);
					Sb all; sb_init(&all);
					sb_puts(&all, hdr);
					char *raw = NULL; size_t rn = 0;
					raw = read_file(log_path, &rn);
					if (raw) sb_putn(&all, raw, rn);
					char *ansi = u2ansi(sb_str(&all), NULL);
					write_file(log_path, ansi, strlen(ansi));
					free(ansi); free(hdr); free(raw); sb_free(&all);
				}
			}
			free(logtxt);
			break;
		}
		free(logtxt);
		int pct = -1;
		double eta = -1;
		bool estimated = false;
		if (job.engine_pct >= 0) { pct = job.engine_pct; eta = elapsed > 0 && pct > 0 && pct < 100 ? elapsed / pct * (100 - pct) : -1; }
		else if (est_bytes > 0 && size > 0) {
			double frac = size / est_bytes;
			if (frac > 0.99) frac = 0.99;
			pct = (int) floor(frac * 100 + 0.5);
			eta = frac > 0.02 && frac < 0.99 ? elapsed * (1 - frac) / frac : -1;
			estimated = true;
		}
		if (pct >= 0) { if (pct < maxpct) pct = maxpct; else maxpct = pct; }
		double idle = (now - last_activity) / 1000.0;
		if (idle > 300 && !warned) { warned = true; snprintf(b, sizeof b, "!! 引擎已 %d 分钟无响应。日志: %s", (int) (idle / 60), log_path); post_str(MSG_LOG, b); }
		char stall[48] = "";
		if (idle > 300) snprintf(stall, sizeof stall, " · ⚠ %d 分钟无响应", (int) (idle / 60));
		const char *phase = job.engine_pct >= 100 ? "② 校验 MD5…" : "② 编码中…";
		if (pct >= 0) {
			char etas[32] = "--:--";
			if (eta >= 0) { char t[24]; fmt_hms(eta, t, sizeof t); snprintf(etas, sizeof etas, "~%s", t); }
			snprintf(b, sizeof b, "%s %s%d%% · 已用 %s · 剩余 %s · %s MB%s", phase, estimated ? "约 " : "", pct, hms, etas, mb, stall);
			jq_set_status(&G.q, handle, pct, pct >= 100 ? "校验 MD5" : NULL);
			if (pct < 100) { char st[40]; snprintf(st, sizeof st, "编码中 %d%%", pct); jq_set_status(&G.q, handle, pct, st); }
			post_prog(PS_WORKING, (float) pct, false, b);
		} else {
			snprintf(b, sizeof b, "%s 已用 %s · 等待引擎进度 · %s MB%s", phase, hms, mb, stall);
			jq_set_status(&G.q, handle, -1, "编码中");
			post_prog(PS_WORKING, 0, true, b);
		}
	}
finish:
	if (remap_tmp) {
		wchar_t *w = u2w(remap_tmp);
		DeleteFileW(w);
		free(w);
		post_str(MSG_LOG, "已清理声道重排临时文件");
		free(remap_tmp);
	}
	InterlockedExchange(&G.encoding, 0);
	post_str(MSG_ENC_DONE, "");
	free(a);
	return 0;
}

/* ========================================================= 进程输出捕获 / 更新检查 ========================================================= */
typedef struct ExeArgs { char exe[1100], arg[1200], dir[1024]; } ExeArgs;
static DWORD WINAPI exe_worker(void *p) {
	ExeArgs *a = (ExeArgs *) p;
	SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
	HANDLE rd, wr;
	CreatePipe(&rd, &wr, &sa, 0);
	SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
	STARTUPINFOW si = {sizeof si};
	si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
	si.hStdOutput = si.hStdError = wr;
	si.wShowWindow = SW_HIDE;
	wchar_t *we = u2w(a->exe), *wa = u2w(a->arg), *wd = u2w(a->dir);
	wchar_t cmd[2600];
	_snwprintf(cmd, 2600, L"\"%s\" %s", we, wa);
	PROCESS_INFORMATION pi;
	if (CreateProcessW(NULL, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, wd, &si, &pi)) {
		CloseHandle(wr);
		char buf[4096];
		DWORD n;
		Sb out; sb_init(&out);
		while (ReadFile(rd, buf, sizeof buf, &n, NULL) && n) sb_putn(&out, buf, n);
		WaitForSingleObject(pi.hProcess, 5000);
		char *u = ansi2u(sb_str(&out), out.n);
		post_str(MSG_TOOL_FRAME + 0, ""); /* 触发刷新占位 */
		char *line = u;
		post_str_i(MSG_LOG, 1, 0, false, line); /* i=1 → 写入 StreamTools 日志 */
		free(u); sb_free(&out);
		CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
	} else post_str_i(MSG_LOG, 1, 0, false, "执行失败");
	CloseHandle(rd);
	free(we); free(wa); free(wd); free(a);
	return 0;
}

static DWORD WINAPI update_worker(void *p) {
	(void) p;
	char res[400] = "";
	HINTERNET s = WinHttpOpen(L"DTSHD-Encoder-C", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0);
	char *body = NULL;
	if (s) {
		WinHttpSetTimeouts(s, 8000, 8000, 8000, 8000);
		HINTERNET c = WinHttpConnect(s, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
		HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", L"/repos/cgyihai/DTSHD.Encoder/releases/latest", NULL, NULL, NULL, WINHTTP_FLAG_SECURE) : NULL;
		if (r && WinHttpSendRequest(r, L"Accept: application/vnd.github+json\r\n", (DWORD) -1, NULL, 0, 0, 0) && WinHttpReceiveResponse(r, NULL)) {
			Sb sb; sb_init(&sb);
			DWORD n;
			char buf[4096];
			while (WinHttpReadData(r, buf, sizeof buf, &n) && n) sb_putn(&sb, buf, n);
			body = sb_take(&sb);
		}
		if (r) WinHttpCloseHandle(r);
		if (c) WinHttpCloseHandle(c);
		WinHttpCloseHandle(s);
	}
	if (!body || !strstr(body, "tag_name")) { snprintf(res, sizeof res, "F|"); }
	else {
		char tag[64] = "", url[256] = "";
		const char *t = strstr(body, "\"tag_name\"");
		if (t && (t = strchr(t + 10, '"')) && (t = strchr(t + 1, '"'))) { t++; const char *e = strchr(t, '"'); if (e) snprintf(tag, sizeof tag, "%.*s", (int) (e - t), t); }
		const char *u = strstr(body, "\"html_url\"");
		if (u && (u = strchr(u + 10, '"')) && (u = strchr(u + 1, '"'))) { u++; const char *e = strchr(u, '"'); if (e) snprintf(url, sizeof url, "%.*s", (int) (e - u), u); }
		int a[3] = {0}, b[3] = {0};
		const char *tv = tag[0] == 'v' || tag[0] == 'V' ? tag + 1 : tag;
		sscanf(tv, "%d.%d.%d", &a[0], &a[1], &a[2]);
		sscanf(APP_VERSION, "%d.%d.%d", &b[0], &b[1], &b[2]);
		int cmp = 0;
		for (int i = 0; i < 3 && !cmp; i++) cmp = a[i] > b[i] ? 1 : a[i] < b[i] ? -1 : 0;
		snprintf(res, sizeof res, "%c|%s|%s", cmp > 0 ? 'N' : 'U', tag, url);
	}
	free(body);
	post_str(MSG_UPDATE_RESULT, res);
	return 0;
}

/* ========================================================= 文件对话框 ========================================================= */
enum { FK_TEXT = 1, FK_CHAN, FK_SINGLE, FK_LOAD, FK_SAVEPROF, FK_TOOLDIR };
static const FluxFileFilter kFiltWav[] = {{"RIFF WAV", "*.wav"}, {"所有文件", "*.*"}};
static const FluxFileFilter kFiltAaf[] = {{"AAF", "*.aaf"}, {"所有文件", "*.*"}};
static const FluxFileFilter kFiltCsv[] = {{"CSV", "*.csv"}, {"所有文件", "*.*"}};
static const FluxFileFilter kFiltOut[] = {{"DTS-HD Master Audio", "*.dtshd"}, {"DTS DVD", "*.cpt"}, {"DTS Music Disc", "*.wav"}, {"所有文件", "*.*"}};
static const FluxFileFilter kFiltProf[] = {{"编码设置", "*.dtsprof"}, {"所有文件", "*.*"}};
static const FluxFileFilter kFiltDts[] = {{"DTS-HD / CPT", "*.dtshd;*.cpt"}, {"所有文件", "*.*"}};

static void open_dialog(int kind, int arg, FluxFileDialogKind k, const char *title, const FluxFileFilter *f, int nf, const char *name, const char *ext, bool multi) {
	FluxFileDialogDesc d = {.kind = k, .title = title, .name = name, .ext = ext, .filters = f, .filter_count = (uint32_t) nf, .multiple = multi};
	flux_filedialog_post(G.app, &d, xtk_msg_i(MSG_FILE, (kind << 16) | arg));
}
static void browse_field(int f, bool save) {
	const FluxFileFilter *flt = kFiltDts;
	int nf = 2;
	const char *ext = "dtshd";
	if (f == TF_AAF_FILE) { flt = kFiltAaf; }
	else if (f == TF_CSV) { flt = kFiltCsv; }
	else if (f == TF_SINGLE || (f >= TF_CH0 && f <= TF_CH7)) { flt = kFiltWav; }
	else if (f == TF_OUTPUT) { flt = kFiltOut; nf = 4; }
	else if (f == TF_PBR_FILE) { flt = kFiltDts; }
	open_dialog(FK_TEXT, f, save ? FLUX_FILEDIALOG_SAVE : FLUX_FILEDIALOG_OPEN, save ? "保存" : "选择文件", flt, nf, NULL, save ? ext : NULL, false);
}

/* ========================================================= StreamTools ========================================================= */
static bool tools_send(Model *m, char *cmd) {
	if (!tools_ready()) { st_log(m, L("Lang.St.EngNotReady")); free(cmd); return false; }
	if (!host_ensure_connected(&G.tools)) { st_log(m, "无法连接 StreamTools 引擎。"); free(cmd); return false; }
	char *bad = NULL;
	char *safe = et_command_paths_safe(cmd, &bad);
	free(cmd);
	if (bad && bad[0]) {
		st_log(m, "!! 以下路径包含 DTS 引擎无法识别的字符，请改用英文/数字命名后重试：");
		st_log(m, bad);
		free(bad); free(safe);
		return false;
	}
	free(bad);
	m->op_status[0] = 0;
	bool ok = host_send(&G.tools, safe);
	char b[8300];
	snprintf(b, sizeof b, ">> %s", safe);
	st_log(m, b);
	free(safe);
	return ok;
}
static bool req(Model *m, int a, int b2, int c) {
	int f[3] = {a, b2, c};
	for (int i = 0; i < 3; i++) if (f[i] >= 0 && !trimmed_dup(tf_get(m, f[i]))[0]) { st_log(m, "请填写所有必填的文件/输出字段。"); return false; }
	return true;
}
static int pending_meta = 0; /* 1 restripe 2 metadata */
static void query_meta(Model *m, int target, const char *file) {
	if (target == 1) { strcpy(m->tf[TF_RE_START] ? (char *) "" : "", ""); }
	if (!file[0] || !path_exists(file) || !tools_ready()) return;
	if (!host_connected(&G.tools)) return;
	pending_meta = target;
	tools_send(m, tc_filemeta(file));
}
static void set_fps_idx(Model *m, int sf, const char *fps) {
	static const char *list[] = {"23.976", "24", "25", "29.97", "29.97 Drop", "30"};
	for (int i = 0; i < 6; i++) if (!_stricmp(list[i], fps)) m->sf[sf] = i;
}
static void load_pbr(Model *m, const char *path) {
	char *t = read_file(path, NULL);
	free(m->pbr); m->pbr = NULL; m->npbr = 0;
	if (!t) { st_log(m, "未找到 pbr 文件"); return; }
	int cap = 256;
	m->pbr = (double *) malloc(sizeof(double) * (size_t) cap);
	char *save = NULL;
	for (char *line = strtok_s(t, "\r\n", &save); line; line = strtok_s(NULL, "\r\n", &save)) {
		char *last = NULL;
		char *p = line + strlen(line);
		while (p > line && !strchr(",\t; ", p[-1])) p--;
		last = p;
		if (p == line) continue;
		char *e = NULL;
		double v = strtod(last, &e);
		if (e == last) continue;
		if (m->npbr == cap) { cap *= 2; m->pbr = (double *) realloc(m->pbr, sizeof(double) * (size_t) cap); }
		m->pbr[m->npbr++] = v;
	}
	free(t);
	char b[80];
	snprintf(b, sizeof b, "PBR：读取 %d 个数据点。", m->npbr);
	st_log(m, b);
}
static char last_pbr_out[1100];

static void handle_tool_frame(Model *m, const char *payload) {
	char b[8300];
	snprintf(b, sizeof b, "<< %s", payload);
	st_log(m, b);
	char *p = trimmed_dup(payload);
	char *tok[16];
	int nt = 0;
	char *sv = NULL;
	for (char *t = strtok_s(p, " ", &sv); t && nt < 16; t = strtok_s(NULL, " ", &sv)) tok[nt++] = t;
	if (nt < 3 || tok[0][0] != 'T') { free(p); return; }
	if (!strcmp(tok[1], "K")) { free(p); return; }
	if (!strcmp(tok[1], "P")) {
		const char *ph = tok[2];
		if (!strcmp(ph, "M")) { snprintf(m->op_status, sizeof m->op_status, "%s", strlen(payload) > 5 ? payload + 5 : payload); m->op_visible = m->op_indet = true; }
		else if (!strcmp(ph, "S")) { snprintf(m->op_status, sizeof m->op_status, "开始分析…"); m->op_visible = m->op_indet = true; }
		else if (!strcmp(ph, "E")) { m->op_visible = m->op_indet = false; snprintf(m->op_status, sizeof m->op_status, "✓ 分析完成"); load_pbr(m, last_pbr_out); }
		free(p);
		return;
	}
	if (!strcmp(tok[1], "F")) {
		int target = pending_meta;
		pending_meta = 0;
		if (target && !strcmp(tok[2], "E")) {
			const char *start = nt >= 4 ? tok[3] : "-";
			char fps[32] = "-";
			if (nt >= 5) { snprintf(fps, sizeof fps, "%s", tok[4]); for (char *c = fps; *c; c++) if (*c == '_') *c = ' '; }
			const char *dial = nt >= 6 ? tok[5] : "-";
			bool has_tc = !strchr(start, '-');
			if (has_tc) {
				if (target == 1) { tf_set(m, TF_RE_START, start); set_fps_idx(m, SF_RE_FPS, fps); }
				else { tf_set(m, TF_META_START, start); set_fps_idx(m, SF_META_FPS, fps); if (strcmp(dial, "-")) tf_set(m, TF_META_DIAL, dial); }
			}
		} else if (target && !strcmp(tok[2], "X")) st_log(m, "读取原始元数据失败（该文件可能无时间码或格式不支持）。");
		free(p);
		return;
	}
	const char *ph = tok[2];
	if (!strcmp(ph, "S")) { m->op_visible = m->op_indet = true; snprintf(m->op_status, sizeof m->op_status, "处理中…"); }
	else if (!strcmp(ph, "E")) m->op_indet = false;
	else if (!strcmp(ph, "C")) {
		m->op_indet = false; m->op_visible = false;
		if (nt >= 4 && !strcmp(tok[3], "0")) { snprintf(m->op_status, sizeof m->op_status, "✓ 完成"); st_log(m, "操作完成。"); }
		else { snprintf(m->op_status, sizeof m->op_status, "✗ 失败"); snprintf(b, sizeof b, "操作失败: %s", nt >= 4 ? payload + (tok[3] - p) : "操作未执行"); st_log(m, b); }
	}
	free(p);
}

static void stream_action(Model *m, int act) {
	char *c;
	switch (act) {
	case ACT_ST_INFO: if (!tf_get(m, TF_INFO_FILE)[0]) { st_log(m, "请选择文件。"); return; } tools_send(m, tc_info(tf_get(m, TF_INFO_FILE))); break;
	case ACT_ST_VERIFY: {
		const char *f = tf_get(m, TF_VERIFY_FILE);
		if (!f[0]) { st_log(m, "请选择文件。"); return; }
		char *exe = path_join(G.tool_dir, "DTSHDVerify.exe");
		if (!path_exists(exe)) { st_log(m, "未找到 DTSHDVerify.exe。"); free(exe); return; }
		ExeArgs *a = (ExeArgs *) calloc(1, sizeof *a);
		snprintf(a->exe, sizeof a->exe, "%s", exe);
		snprintf(a->arg, sizeof a->arg, "\"%s\"", f);
		snprintf(a->dir, sizeof a->dir, "%s", G.tool_dir);
		free(exe);
		char b[1300];
		snprintf(b, sizeof b, ">> DTSHDVerify %s", f);
		st_log(m, b);
		HANDLE t = CreateThread(NULL, 0, exe_worker, a, 0, NULL);
		if (t) CloseHandle(t);
		break;
	}
	case ACT_ST_SPLIT: if (!req(m, TF_SPLIT_IN, TF_SPLIT_O1, TF_SPLIT_O2)) return; tools_send(m, tc_split(tf_get(m, TF_SPLIT_IN), tf_get(m, TF_SPLIT_TC), tf_get(m, TF_SPLIT_O1), tf_get(m, TF_SPLIT_O2))); break;
	case ACT_ST_JOIN: if (!req(m, TF_JOIN_1, TF_JOIN_2, TF_JOIN_OUT)) return; tools_send(m, tc_join(tf_get(m, TF_JOIN_OUT), tf_get(m, TF_JOIN_1), tf_get(m, TF_JOIN_2))); break;
	case ACT_ST_TRIM: if (!req(m, TF_TRIM_IN, TF_TRIM_OUT, -1)) return; tools_send(m, tc_trim(tf_get(m, TF_TRIM_IN), tf_get(m, TF_TRIM_S), tf_get(m, TF_TRIM_E), tf_get(m, TF_TRIM_OUT))); break;
	case ACT_ST_SIL:
		if (!req(m, TF_SIL_IN, TF_SIL_OUT, -1)) return;
		if (!strcmp(tf_get(m, TF_SIL_HEAD), "00:00:00:00") && !strcmp(tf_get(m, TF_SIL_TAIL), "00:00:00:00")) { st_log(m, "头部或尾部静音至少一个需为非零。"); return; }
		tools_send(m, tc_addsilence(tf_get(m, TF_SIL_OUT), tf_get(m, TF_SIL_IN), tf_get(m, TF_SIL_HEAD), tf_get(m, TF_SIL_TAIL), tf_get(m, TF_SIL_NEW)));
		break;
	case ACT_ST_RESTRIPE: {
		static const char *fl[] = {"23.976", "24", "25", "29.97", "29.97 Drop", "30"};
		if (!req(m, TF_RE_FILE, -1, -1)) return;
		tools_send(m, tc_restripe(tf_get(m, TF_RE_FILE), tf_get(m, TF_RE_START), fl[m->sf[SF_RE_FPS]]));
		break;
	}
	case ACT_ST_META: {
		static const char *fl[] = {"23.976", "24", "25", "29.97", "29.97 Drop", "30"};
		if (!req(m, TF_META_FILE, -1, -1)) return;
		tools_send(m, tc_metadata(tf_get(m, TF_META_FILE), tf_get(m, TF_META_START), fl[m->sf[SF_META_FPS]], tf_get(m, TF_META_DIAL)));
		break;
	}
	case ACT_ST_APPEND: {
		if (!tf_get(m, TF_APPEND_OUT)[0]) { st_log(m, "请填写输出文件。"); return; }
		Sb s; sb_init(&s);
		sb_printf(&s, "T A \"%s\"", tf_get(m, TF_APPEND_OUT));
		int n = 0;
		for (int i = 0; i < m->nrows_append; i++) {
			char *f = trimmed_dup(tf_get(m, TF_APP + i * 3));
			if (f[0]) { sb_printf(&s, " \"%s\" \"%s\" \"%s\"", f, tf_get(m, TF_APP + i * 3 + 1), tf_get(m, TF_APP + i * 3 + 2)); n++; }
			free(f);
		}
		if (!n) { st_log(m, "请至少添加一个输入文件。"); sb_free(&s); return; }
		tools_send(m, sb_take(&s));
		break;
	}
	case ACT_ST_PBR: {
		const char *f = tf_get(m, TF_PBR_FILE);
		if (!f[0]) { st_log(m, "请选择文件。"); return; }
		char *o = path_change_ext(f, ".dtspbr");
		snprintf(last_pbr_out, sizeof last_pbr_out, "%s", o);
		free(m->pbr); m->pbr = NULL; m->npbr = 0;
		tools_send(m, tc_pbr(f, o));
		free(o);
		break;
	}
	case ACT_ST_RAW: if (tf_get(m, TF_RAWCMD)[0]) tools_send(m, sdup(tf_get(m, TF_RAWCMD))); break;
	case ACT_ST_CANCEL: tools_send(m, sdup(TC_CANCEL)); break;
	case ACT_ST_ADDROW: if (m->nrows_append < APP_ROWS) m->nrows_append++; break;
	}
	(void) c;
}

/* ========================================================= 主题 ========================================================= */
/* ---------- 独立弹窗窗口（队列/预览/日志） ---------- */
#define LT(m, zh, en) ((m)->sf[SF_LANG] == 1 ? (en) : (zh))
static DlgWin *g_dlgs[DK_COUNT];
static void theme_flags(Model *m, FluxThemeMode *mode, bool *dark) {
	*mode = m->sf[SF_THEME] == 1 ? FLUX_THEME_LIGHT : m->sf[SF_THEME] == 2 ? FLUX_THEME_DARK : FLUX_THEME_SYSTEM;
	*dark = *mode == FLUX_THEME_DARK || (*mode == FLUX_THEME_SYSTEM && flux_theme_systemdark());
}
static void dlg_apply_theme(DlgWin *d, Model *m) {
	FluxThemeMode mode; bool dark;
	theme_flags(m, &mode, &dark);
	flux_theme_setmode(flux_app_theme(d->app), mode);
	flux_window_setdark(flux_app_window(d->app), dark);
	flux_app_redraw(d->app);
}
static void clip_copy(HWND h, const char *utf8) {
	int n = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, NULL, 0);
	HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (size_t) n * sizeof(wchar_t));
	if (!g) return;
	wchar_t *w = (wchar_t *) GlobalLock(g);
	MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, n);
	GlobalUnlock(g);
	if (OpenClipboard(h)) { EmptyClipboard(); if (!SetClipboardData(CF_UNICODETEXT, g)) GlobalFree(g); CloseClipboard(); }
	else GlobalFree(g);
}
static void dlg_update(void *model, XtkMsg msg) {
	DlgWin *d = (DlgWin *) model;
	if (msg.tag == MSG_ACT) {
		if (msg.i == ACT_DLG_CLOSE) { flux_window_close(flux_app_window(d->app)); return; }
		if (msg.i == ACT_DLG_COPY) { clip_copy(d->hwnd, d->kind == DK_LOG ? sb_str(&d->m->log) : (d->text ? d->text : "")); return; }
		app_update(d->m, msg);
		if (G.app) flux_app_post(G.app, xtk_msg(MSG_RESIZE));
	} else if (msg.tag == MSG_JOB_SEL) app_update(d->m, msg);
}
static void dlg_free(DlgWin *d) {
	if (d->rt) xtk_rt_destroy(d->rt);
	if (d->host) flux_host_destroy(d->host);
	if (d->app) flux_app_destroy(d->app);
	free(d->text);
	free(d);
}
static void dlg_open(Model *m, int kind, const char *wtitle, const char *heading, const char *sub, const char *text) {
	DlgWin *d = g_dlgs[kind];
	if (d && IsWindow(d->hwnd)) {
		if (kind == DK_CFG || kind == DK_CMD) { free(d->text); d->text = sdup(text ? text : ""); }
		snprintf(d->heading, sizeof d->heading, "%s", heading);
		snprintf(d->sub, sizeof d->sub, "%s", sub);
		ShowWindow(d->hwnd, SW_RESTORE);
		SetForegroundWindow(d->hwnd);
		flux_app_post(d->app, xtk_msg(MSG_JOBS_CHANGED));
		return;
	}
	if (d) { dlg_free(d); g_dlgs[kind] = NULL; }
	d = (DlgWin *) calloc(1, sizeof *d);
	d->m = m; d->kind = kind;
	snprintf(d->heading, sizeof d->heading, "%s", heading);
	snprintf(d->sub, sizeof d->sub, "%s", sub);
	d->text = sdup(text ? text : "");
	MultiByteToWideChar(CP_UTF8, 0, wtitle, -1, d->wtitle, 160);
	FluxThemeMode mode; bool dark;
	theme_flags(m, &mode, &dark);
	FluxAppCfg cfg = {.title = d->wtitle, .width = 880, .height = 620, .theme = mode, .backdrop = m->bf[BF_MICA] ? FLUX_BACKDROP_MICA : FLUX_BACKDROP_NONE, .user = d};
	d->app = flux_app_create(&cfg);
	d->host = d->app ? flux_app_attachhost(d->app) : NULL;
	d->rt = d->host ? flux_app_createruntime(d->app, d, dlg_update, dlgwin_view) : NULL;
	if (!d->rt) { dlg_free(d); return; }
	g_dlgs[kind] = d;
	d->hwnd = flux_app_hwnd(d->app);
	HWND mh = flux_app_hwnd(G.app);
	SetWindowLongPtrW(d->hwnd, GWLP_HWNDPARENT, (LONG_PTR) mh);
	/* fluxent already scales cfg width/height by system DPI at creation - only re-center here */
	RECT r, dr;
	GetWindowRect(mh, &r);
	GetWindowRect(d->hwnd, &dr);
	int w = dr.right - dr.left, h = dr.bottom - dr.top;
	SetWindowPos(d->hwnd, NULL, r.left + ((r.right - r.left) - w) / 2, r.top + ((r.bottom - r.top) - h) / 2, 0, 0, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSIZE);
	dlg_apply_theme(d, m);
}
static void dlg_tick(void) {
	static DWORD last;
	DWORD now = GetTickCount();
	bool slice = now - last >= 250;
	for (int k = 0; k < DK_COUNT; k++) {
		DlgWin *d = g_dlgs[k];
		if (!d) continue;
		if (!IsWindow(d->hwnd)) { dlg_free(d); g_dlgs[k] = NULL; continue; }
		if (!slice) continue;
		if (k == DK_QUEUE) flux_app_post(d->app, xtk_msg(MSG_JOBS_CHANGED));
		else if (k == DK_LOG) {
			size_t len = strlen(sb_str(&d->m->log));
			if (len != d->last_len) { d->last_len = len; flux_app_post(d->app, xtk_msg(MSG_JOBS_CHANGED)); }
		}
	}
	if (slice) last = now;
}
static void dlg_apply_theme_all(Model *m) {
	for (int k = 0; k < DK_COUNT; k++) if (g_dlgs[k] && IsWindow(g_dlgs[k]->hwnd)) dlg_apply_theme(g_dlgs[k], m);
}

static void apply_theme(Model *m) {
	if (!G.app) return;
	FluxThemeMode mode = m->sf[SF_THEME] == 1 ? FLUX_THEME_LIGHT : m->sf[SF_THEME] == 2 ? FLUX_THEME_DARK : FLUX_THEME_SYSTEM;
	flux_theme_setmode(flux_app_theme(G.app), mode);
	bool dark = mode == FLUX_THEME_DARK || (mode == FLUX_THEME_SYSTEM && flux_theme_systemdark());
	flux_window_setdark(flux_app_window(G.app), dark);
	flux_app_redraw(G.app);
	dlg_apply_theme_all(m);
}
static void apply_backdrop(Model *m) {
	if (!G.app) return;
	flux_window_setbackdrop(flux_app_window(G.app), m->bf[BF_MICA] ? FLUX_BACKDROP_MICA : FLUX_BACKDROP_NONE);
}

/* ========================================================= 动作 ========================================================= */
static void split_lines(char *s, char **out, int *n, int cap) {
	char *sv = NULL;
	for (char *t = strtok_s(s, "\r\n", &sv); t && *n < cap; t = strtok_s(NULL, "\r\n", &sv)) if (*t) out[(*n)++] = t;
}

static void start_encode(Model *m) {
	if (!toolset_ready()) { app_log(m, "工具集未就绪，请到「设置」配置 Tool 目录。"); return; }
	if (G.encoding) { app_log(m, "已有编码任务在进行中。"); return; }
	EncArgs *a = (EncArgs *) calloc(1, sizeof *a);
	build_settings(m, &a->s);
	if (!a->s.save_name[0]) { app_log(m, "请先指定输出文件。"); free(a); return; }
	if (!a->s.input_order[0]) { app_log(m, "请先选择输入文件。"); free(a); return; }
	/* ValidateInputs */
	const char *verr = NULL;
	if (!m->bf[BF_SINGLE]) {
		char lab[12][8];
		int nl = layout_channels(m, lab);
		for (int i = 0; i < nl; i++) if (fld_empty(m, TF_CH0 + i)) { verr = "请填入所有声道的输入文件。"; break; }
		if (!verr) {
			int b0 = 0, r0 = 0;
			for (int i = 0; i < nl && !verr; i++) {
				if (m->row[i].bits <= 0 || m->row[i].rate <= 0) continue;
				if (!b0) { b0 = m->row[i].bits; r0 = m->row[i].rate; }
				if (m->row[i].bits != b0) verr = "各输入文件的位宽不一致。";
				else if (m->row[i].rate != r0) verr = "各输入文件的采样率不一致。";
			}
			if (!verr && r0 && r0 != a->s.sample_rate) { static char t[128]; snprintf(t, sizeof t, "输入文件采样率 %d Hz 与所选采样率 %d Hz 不符。", r0, a->s.sample_rate); verr = t; }
		}
		if (!verr && a->s.use_aaf && !a->s.aaf_file[0]) verr = "已启用 AAF，但未加载 AAF 文件。";
		if (!verr && a->s.use9624 && a->s.dmx20) verr = "96/24 Core 不能与 2.0 下混同时使用。";
	}
	if (verr) { show_info(m, "无法编码", verr); app_log(m, verr); free(a); return; }
	a->single = m->bf[BF_SINGLE];
	char *sp = trimmed_dup(tf_get(m, TF_SINGLE));
	snprintf(a->single_path, sizeof a->single_path, "%s", sp);
	free(sp);
	a->layout = cur_layout_id(m);
	char lab[12][8];
	a->channels = layout_channels(m, lab);
	a->total_sec = m->single.sec;
	if (!a->single) { a->total_sec = 0; for (int i = 0; i < 8; i++) if (m->row[i].sec > a->total_sec) a->total_sec = m->row[i].sec; }
	if (a->single) { int64_t z = file_size(a->single_path); if (z > 0) a->input_bytes = z; }
	else for (int i = 0; i < a->channels; i++) { int64_t z = file_size(tf_get(m, TF_CH0 + i)); if (z > 0) a->input_bytes += z; }
	snprintf(a->tool_dir, sizeof a->tool_dir, "%s", G.tool_dir);
	m->pstate = PS_WORKING;
	m->progress = 0; m->indeterminate = true;
	snprintf(m->progress_text, sizeof m->progress_text, "① 准备中…");
	HANDLE t = CreateThread(NULL, 0, encode_worker, a, 0, NULL);
	if (t) CloseHandle(t); else { free(a); app_log(m, "无法启动编码线程。"); }
}

static void do_abort(Model *m) {
	EncodeJob snap[MAX_JOBS];
	int n = jq_snapshot(&G.q, snap, MAX_JOBS), handle = -1;
	if (m->sel_job > 0) handle = m->sel_job;
	else for (int i = 0; i < n; i++) if (strstr(snap[i].status, "编码") || strstr(snap[i].status, "PBR") || strstr(snap[i].status, "MD5")) { handle = snap[i].handle; break; }
	if (handle < 0) { app_log(m, "没有可终止的任务（请在队列中选择，或等任务开始）。"); return; }
	InterlockedExchange(&G.aborted, 1);
	jq_cancel(&G.q, &G.enc, handle);
	char b[64];
	snprintf(b, sizeof b, "终止任务 #%d", handle);
	app_log(m, b);
	jq_set_status(&G.q, handle, -1, "已停止");
	m->pstate = PS_IDLE; m->progress = 0; m->indeterminate = false;
	snprintf(m->progress_text, sizeof m->progress_text, "✗ 已停止编码");
}

static void reset_defaults(Model *m) {
	char *keep[11];
	for (int i = 0; i < 8; i++) keep[i] = sdup(tf_get(m, TF_CH0 + i));
	keep[8] = sdup(tf_get(m, TF_SINGLE)); keep[9] = sdup(tf_get(m, TF_OUTPUT));
	int layout = m->sf[SF_LAYOUT];
	init_encode_defaults(m);
	m->sf[SF_LAYOUT] = layout;
	for (int i = 0; i < 8; i++) { tf_set(m, TF_CH0 + i, keep[i]); free(keep[i]); }
	tf_set(m, TF_SINGLE, keep[8]); tf_set(m, TF_OUTPUT, keep[9]); free(keep[8]); free(keep[9]);
	apply_layout_downmix_defaults(m);
	app_log(m, "已恢复默认编码设置。");
	autofill_tc(m);
}

static void handle_act(Model *m, int act) {
	if (act >= ACT_BROWSE_CH && act < ACT_BROWSE_CH + 8) {
		char lab[12][8];
		layout_channels(m, lab);
		open_dialog(FK_CHAN, act - ACT_BROWSE_CH, FLUX_FILEDIALOG_OPEN, "选择声道文件", kFiltWav, 2, NULL, NULL, false);
		return;
	}
	if (act >= ACT_ROW_BROWSE && act < ACT_ROW_BROWSE + APP_ROWS) { browse_field(TF_APP + (act - ACT_ROW_BROWSE) * 3, false); return; }
	if (act >= ACT_ROW_REMOVE && act < ACT_ROW_REMOVE + APP_ROWS) {
		int r = act - ACT_ROW_REMOVE;
		if (m->nrows_append > 1) {
			for (int i = r; i < m->nrows_append - 1; i++) for (int k = 0; k < 3; k++) tf_set(m, TF_APP + i * 3 + k, tf_get(m, TF_APP + (i + 1) * 3 + k));
			m->nrows_append--;
		}
		return;
	}
	if (act >= ACT_ST_INFO && act <= ACT_ST_ADDROW) { stream_action(m, act); return; }
	switch (act) {
	case ACT_RESET: reset_defaults(m); break;
	case ACT_LOAD: open_dialog(FK_LOAD, 0, FLUX_FILEDIALOG_OPEN, "加载编码设置", kFiltProf, 2, NULL, NULL, false); break;
	case ACT_SAVE: {
		char *p = profile_default_path();
		char b[1200];
		if (profile_save(m, p)) snprintf(b, sizeof b, "设置已保存: %s", p); else snprintf(b, sizeof b, "保存设置失败: %s", p);
		app_log(m, b);
		free(p);
		break;
	}
	case ACT_SAVEAS: open_dialog(FK_SAVEPROF, 0, FLUX_FILEDIALOG_SAVE, "另存为编码设置", kFiltProf, 2, "profile", "dtsprof", false); break;
	case ACT_CLEARALL: for (int i = 0; i < 8; i++) { tf_set(m, TF_CH0 + i, ""); row_path_changed(m, i); } tf_set(m, TF_SINGLE, ""); single_changed(m); app_log(m, "已清除全部导入轨道。"); break;
	case ACT_BROWSE_SINGLE: open_dialog(FK_SINGLE, 0, FLUX_FILEDIALOG_OPEN, "选择音频文件", kFiltWav, 2, NULL, NULL, false); break;
	case ACT_BROWSE_OUT: browse_field(TF_OUTPUT, true); break;
	case ACT_BROWSE_AAF: browse_field(TF_AAF_FILE, false); break;
	case ACT_BROWSE_CSV: browse_field(TF_CSV, false); break;
	case ACT_ENCODE: start_encode(m); break;
	case ACT_ABORT: do_abort(m); break;
	case ACT_QUEUE: dlg_open(m, DK_QUEUE, LT(m, "编码队列", "Encode Queue"), LT(m, "编码队列", "Encode Queue"), LT(m, "关闭本窗口不会终止编码。编码由后台引擎驱动，可随时打开查看进度。", "Closing this window does not stop encoding. The background engine keeps running; reopen to check progress."), NULL); break;
	case ACT_PREV_CFG: {
		char *t;
		encode_cfg_text(m, &t);
		dlg_open(m, DK_CFG, LT(m, "预览", "Preview"), L("Lang.Encode.PreviewCfg"), LT(m, "CfgWriter 生成的 .cfg 内容", "Contents of the .cfg generated by CfgWriter"), t);
		free(t);
		break;
	}
	case ACT_PREV_CMD: {
		EncodeSettings *s = (EncodeSettings *) malloc(sizeof *s);
		build_settings(m, s);
		snprintf(s->cfg_path, sizeof s->cfg_path, "%s\\<job>\\%s.cfg", G.queue_dir, s->save_name);
		char *c = cmd_build_encode(s, false, NULL);
		dlg_open(m, DK_CMD, LT(m, "预览", "Preview"), L("Lang.Encode.PreviewCmd"), LT(m, "DtsJobQueue.exe 命令行参数", "DtsJobQueue.exe command-line arguments"), c);
		free(c); free(s);
		break;
	}
	case ACT_VIEWLOG: dlg_open(m, DK_LOG, LT(m, "预览", "Preview"), L("Lang.Encode.ViewLog"), LT(m, "引擎与编码过程的诊断日志（实时）", "Diagnostic log of the engine and encode process (live)"), NULL); break;
	case ACT_Q_UP: if (m->sel_job > 0) jq_move(&G.q, &G.enc, m->sel_job, -1); break;
	case ACT_Q_DOWN: if (m->sel_job > 0) jq_move(&G.q, &G.enc, m->sel_job, 1); break;
	case ACT_Q_CLEARDONE: jq_clear_completed(&G.q); app_log(m, "已清除全部已完成任务。"); break;
	case ACT_Q_CLEAR:
		if (m->sel_job > 0) {
			EncodeJob j;
			if (jq_get(&G.q, m->sel_job, &j)) { if (strstr(j.status, "编码")) jq_cancel(&G.q, &G.enc, j.handle); jq_remove_local(&G.q, j.handle); }
			m->sel_job = 0;
		} else app_log(m, "请先在队列中选择要清除的任务。");
		break;
	case ACT_BROWSE_TOOLDIR: open_dialog(FK_TOOLDIR, 0, FLUX_FILEDIALOG_FOLDER, "选择工具集目录", NULL, 0, NULL, NULL, false); break;
	case ACT_DETECT: snprintf(G.tool_dir, sizeof G.tool_dir, "%s", tf_get(m, TF_TOOLDIR)); refresh_engine_state(m); break;
	case ACT_OPENDIR: if (dir_exists(tf_get(m, TF_TOOLDIR))) open_shell(tf_get(m, TF_TOOLDIR)); break;
	case ACT_SAVE_RECONNECT: {
		char *t = trimmed_dup(tf_get(m, TF_TOOLDIR));
		snprintf(G.tool_dir, sizeof G.tool_dir, "%s", t);
		free(t);
		settings_save(m);
		host_shutdown(&G.enc); host_shutdown(&G.tools);
		host_set_toolDir(&G.enc, G.tool_dir); host_set_toolDir(&G.tools, G.tool_dir);
		refresh_engine_state(m);
		if (toolset_ready()) { host_ensure_connected_async(&G.enc); host_ensure_connected_async(&G.tools); }
		show_info(m, "引擎", toolset_ready() ? "已重连引擎。" : "未能连接引擎，请检查目录与 DtsJobQueue.exe。");
		break;
	}
	case ACT_GITHUB: open_shell("https://github.com/" APP_REPO_OWNER "/" APP_REPO_NAME); break;
	case ACT_CHECKUPD: snprintf(m->update_status, sizeof m->update_status, "正在检查更新…"); m->update_avail = false; { HANDLE t = CreateThread(NULL, 0, update_worker, NULL, 0, NULL); if (t) CloseHandle(t); } break;
	case ACT_DOWNLOAD: open_shell(m->download_url[0] ? m->download_url : "https://github.com/" APP_REPO_OWNER "/" APP_REPO_NAME "/releases"); break;
	}
}

/* ========================================================= 消息分发 ========================================================= */
void app_update(void *model, XtkMsg msg) {
	Model *m = (Model *) model;
	int t = msg.tag;
	if (t >= MSG_SEL_BASE) {
		int id = t - MSG_SEL_BASE;
		if (id < 0 || id >= SF_COUNT) return;
		if (id == SF_LAYOUT) {
			if (msg.i != m->sf[SF_LAYOUT]) { m->sf[SF_LAYOUT] = msg.i; clear_rows(m); apply_layout_downmix_defaults(m); }
			return;
		}
		m->sf[id] = msg.i;
		if (id == SF_FRAMERATE) autofill_tc(m);
		else if (id == SF_THEME) { apply_theme(m); settings_save(m); }
		else if (id == SF_LANG) { lang_set(msg.i == 1 ? LANG_EN : LANG_ZH); settings_save(m); refresh_engine_state(m); }
		return;
	}
	switch (t) {
	case MSG_NAV: m->prev_page = m->page; m->page = msg.i; break;
	case MSG_RESIZE: break;
	case MSG_TEXT: {
		int f = msg.i;
		if (f < 0 || f >= TF_COUNT) break;
		tf_set(m, f, (const char *) msg.ptr);
		if (f == TF_SINGLE) single_changed(m);
		else if (f >= TF_CH0 && f <= TF_CH7) row_path_changed(m, f - TF_CH0);
		else if (f == TF_RE_FILE) { char *p = trimmed_dup(tf_get(m, f)); query_meta(m, 1, p); free(p); }
		else if (f == TF_META_FILE) { char *p = trimmed_dup(tf_get(m, f)); query_meta(m, 2, p); free(p); }
		break;
	}
	case MSG_BOOL: {
		int f = msg.i;
		if (f < 0 || f >= BF_COUNT) break;
		m->bf[f] = msg.b;
		if (f == BF_MICA) { apply_backdrop(m); settings_save(m); }
		else if (f == BF_TIPS || f == BF_ANIM || f == BF_AUTOUPD || f == BF_AUTODETECT) settings_save(m);
		break;
	}
	case MSG_RADIO_MODE: if (msg.b) m->bf[BF_SINGLE] = msg.i != 0; break;
	case MSG_FADER: {
		double v = floor((double) msg.f * 2.0 + 0.5) / 2.0;
		char b[24];
		if (v <= -59.5) strcpy(b, "INF"); else snprintf(b, sizeof b, "%.1f", v);
		tf_set(m, msg.i, b);
		break;
	}
	case MSG_ACT: handle_act(m, msg.i); break;
	case MSG_BROWSE: browse_field(msg.i, false); break;
	case MSG_BROWSE_SAVE: browse_field(msg.i, true); break;
	case MSG_FILE: {
		if (!msg.b || !msg.ptr) break;
		char *paths = sdup((const char *) msg.ptr);
		char *lines[64];
		int n = 0;
		split_lines(paths, lines, &n, 64);
		int kind = msg.i >> 16, arg = msg.i & 0xFFFF;
		if (n) {
			if (kind == FK_TEXT) {
				tf_set(m, arg, lines[0]);
				if (arg == TF_SINGLE) single_changed(m);
				else if (arg == TF_RE_FILE) query_meta(m, 1, lines[0]);
				else if (arg == TF_META_FILE) query_meta(m, 2, lines[0]);
				else if (arg == TF_OUTPUT) {}
			} else if (kind == FK_SINGLE) { tf_set(m, TF_SINGLE, lines[0]); single_changed(m); }
			else if (kind == FK_CHAN) { char lab[12][8]; layout_channels(m, lab); char *one[1] = {lines[0]}; import_channel_files(m, one, 1, lab[arg]); }
			else if (kind == FK_LOAD) { char b[1200]; if (profile_load(m, lines[0])) snprintf(b, sizeof b, "已加载设置: %s", lines[0]); else snprintf(b, sizeof b, "无法解析设置文件: %s", lines[0]); app_log(m, b); apply_layout_downmix_defaults(m); }
			else if (kind == FK_SAVEPROF) {
				char *p = lines[0];
				char *full = !strcmp(path_ext(p), "") ? path_change_ext(p, ".dtsprof") : sdup(p);
				char b[1200];
				if (profile_save(m, full)) { snprintf(b, sizeof b, "设置已另存为: %s", full); explorer_select(full); } else snprintf(b, sizeof b, "另存为失败: %s", full);
				app_log(m, b);
				free(full);
			} else if (kind == FK_TOOLDIR) { tf_set(m, TF_TOOLDIR, lines[0]); snprintf(G.tool_dir, sizeof G.tool_dir, "%s", lines[0]); refresh_engine_state(m); }
		}
		free(paths);
		break;
	}
	case MSG_DROP: {
		if (!msg.ptr) break;
		char *paths = sdup((const char *) msg.ptr);
		char *lines[64];
		int n = 0;
		split_lines(paths, lines, &n, 64);
		if (m->page == 0 && n) import_files(m, lines, n);
		free(paths);
		break;
	}
	case MSG_DLG: {
		if (m->dialog == DLG_CONFIRM) { G.confirm_result = msg.i == 1; SetEvent(G.confirm_evt); }
		m->dialog = DLG_NONE;
		break;
	}
	case MSG_CONFIRM_ASK: {
		char *s = sdup((const char *) msg.ptr);
		char *nl = strchr(s, '\n');
		if (nl) *nl = 0;
		m->dialog = DLG_CONFIRM;
		snprintf(m->dlg_title, sizeof m->dlg_title, "%s", s);
		sset(&m->dlg_text, nl ? nl + 1 : "");
		free(s);
		break;
	}
	case MSG_LOG:
		if (msg.i == 1) st_log(m, (const char *) msg.ptr); else app_log(m, (const char *) msg.ptr);
		break;
	case MSG_ENG_STATE: refresh_engine_state(m); break;
	case MSG_TOOL_FRAME: if (msg.ptr && ((const char *) msg.ptr)[0]) handle_tool_frame(m, (const char *) msg.ptr); break;
	case MSG_ENC_PROGRESS:
		m->pstate = msg.i; m->progress = msg.f; m->indeterminate = msg.b;
		snprintf(m->progress_text, sizeof m->progress_text, "%s", (const char *) msg.ptr);
		break;
	case MSG_ENC_DONE: if (m->pstate == PS_WORKING) { m->pstate = PS_IDLE; m->indeterminate = false; } break;
	case MSG_ENC_ERROR: {
		char *s = sdup((const char *) msg.ptr);
		char *nl = strchr(s, '\n');
		if (nl) { *nl = 0; show_info(m, s, nl + 1); } else show_info(m, "路径无法被 DTS 引擎识别", s);
		free(s);
		break;
	}
	case MSG_JOBS_CHANGED: break;
	case MSG_UPDATE_RESULT: {
		const char *r = (const char *) msg.ptr;
		char b[256];
		if (r[0] == 'F') snprintf(m->update_status, sizeof m->update_status, "检查失败：网络不可用、API 限流或暂无发布版本。");
		else {
			char tag[64] = "", url[256] = "";
			sscanf(r + 2, "%63[^|]|%255s", tag, url);
			if (r[0] == 'N') { snprintf(b, sizeof b, "发现新版本 %s（当前 %s）。", tag, APP_VERSION); snprintf(m->download_url, sizeof m->download_url, "%s", url); m->update_avail = true; }
			else snprintf(b, sizeof b, "已是最新版本（%s）。", APP_VERSION);
			snprintf(m->update_status, sizeof m->update_status, "%s", b);
		}
		break;
	}
	case MSG_ST_TAB: m->st_tab = msg.i; break;
	case MSG_JOB_SEL: if (msg.b) m->sel_job = msg.i; break;
	}
}

static void CALLBACK resize_timer(HWND h, UINT msg, UINT_PTR id, DWORD t) {
	(void) h; (void) msg; (void) id; (void) t;
	if (!G.app || !G.m) return;
	dlg_tick();
	{
		static int navt;
		if (getenv("DTS_NAVTEST") && ++navt > 15 && navt % 12 == 0)
			flux_app_post(G.app, xtk_msg_i(MSG_NAV, (navt / 30) % 2 == 1 ? 1 : 0));
	}
	{
		static int boot;
		const char *dd = getenv("DTS_DLG");
		if (dd && boot >= 0 && ++boot > 16) {
			boot = -1;
			handle_act(G.m, !_stricmp(dd, "queue") ? ACT_QUEUE : !_stricmp(dd, "cfg") ? ACT_PREV_CFG : !_stricmp(dd, "cmd") ? ACT_PREV_CMD : ACT_VIEWLOG);
		}
	}
	FluxSize fs = flux_window_size(flux_app_window(G.app));
	UINT dpi = GetDpiForWindow(flux_app_hwnd(G.app));
	if (!dpi) dpi = 96;
	int lw = (int) (fs.w * 96.0f / dpi + 0.5f);
	int lh = (int) (fs.h * 96.0f / dpi + 0.5f);
	extern bool g_flux_nav_pane_open;
	bool navopen = g_flux_nav_pane_open;
	bool dirty = false;
	if (lw > 200 && lw != G.m->win_w) { G.m->win_w = lw; dirty = true; }
	if (lh > 200 && lh != G.m->win_h) { G.m->win_h = lh; dirty = true; }
	/* nav toggle: collapse rebuilds at once (wide content is clipped while the area grows -> no blank strip);
	   expand waits for the pane animation (~300ms) so the squeeze does not hitch mid-flight */
	static DWORD nav_pending_since;
	if (navopen != G.m->nav_open) {
		if (!nav_pending_since) nav_pending_since = GetTickCount();
		if (!navopen || GetTickCount() - nav_pending_since >= 300) {
			G.m->nav_open = navopen; dirty = true; nav_pending_since = 0;
		}
	} else nav_pending_since = 0;
	if (dirty) flux_app_post(G.app, xtk_msg(MSG_RESIZE));
}

static void CALLBACK winfix_timer(HWND h, UINT msg, UINT_PTR id, DWORD t) {
	(void) msg; (void) t;
	KillTimer(h, id);
	/* no-op: fluxent now clamps + centers the window at creation time, so there is
	   nothing to correct and no visible jump. Timer kept as a harmless one-shot. */
}

void app_on_start(FluxApp *app, void *user) {
	Model *m = (Model *) user;
	G.app = app;
	G.m = m;
	G.confirm_evt = CreateEventW(NULL, TRUE, FALSE, NULL);
	wchar_t tmp[MAX_PATH];
	GetTempPathW(MAX_PATH, tmp);
	/* extract embedded app icon PNG for the fluxent titlebar bitmap ("img:applogo") */
	{
		wchar_t ipath[MAX_PATH];
		swprintf(ipath, MAX_PATH, L"%lsdts_hd_appicon.png", tmp);
		HANDLE hf = CreateFileW(ipath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		if (hf != INVALID_HANDLE_VALUE) {
			DWORD wr = 0;
			WriteFile(hf, kAppIconPng, kAppIconPngSize, &wr, NULL);
			CloseHandle(hf);
		}
	}
	char *u = w2u(tmp);
	char *q = path_join(u, "DTS-HD_Encoder_Queue");
	snprintf(G.queue_dir, sizeof G.queue_dir, "%s", q);
	mkdirs(q);
	jq_init(&G.q, q);
	G.q.on_changed = on_jobs_changed;
	free(u); free(q);
	engines_init(m);
	HWND h = flux_app_hwnd(app);
	HICON ic = (HICON) LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED);
	if (ic) { SendMessageW(h, WM_SETICON, ICON_BIG, (LPARAM) ic); SendMessageW(h, WM_SETICON, ICON_SMALL, (LPARAM) ic); }
	/* 启动尺寸修正（延迟执行）：框架在 on_start 之后还会按未缩放尺寸摆放窗口，
	   故用一次性定时器在 600ms 后按真实 DPI 放大到逻辑 1280x800（钳制到工作区）。 */
	SetTimer(h, 42, 600, winfix_timer);
	SetTimer(h, 43, 100, resize_timer);
	/* 启动即读取真实窗口尺寸，避免首次 40ms 轮询发现尺寸"不符"而触发一次冗余全树重建 */
	m->win_w = 1440;
	m->win_h = 940;
	{
		FluxSize fs0 = flux_window_size(flux_app_window(app));
		UINT dpi0 = GetDpiForWindow(h);
		if (!dpi0) dpi0 = 96;
		int lw0 = (int) (fs0.w * 96.0f / dpi0 + 0.5f), lh0 = (int) (fs0.h * 96.0f / dpi0 + 0.5f);
		if (lw0 > 200) m->win_w = lw0;
		if (lh0 > 200) m->win_h = lh0;
	}
	apply_theme(m);
	apply_backdrop(m);
	if (m->bf[BF_AUTOUPD]) { HANDLE t = CreateThread(NULL, 0, update_worker, NULL, 0, NULL); if (t) CloseHandle(t); }
	/* test seed: DTS_SEED file lines -> inputs, DTS_SEED_OUT -> output path */
	{ const char *seed = getenv("DTS_SEED");
	  if (seed && seed[0]) {
		FILE *f = fopen(seed, "rb");
		if (f) { fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
			char *buf = (char *) malloc(sz + 1); fread(buf, 1, sz, f); buf[sz] = 0; fclose(f);
			char *lines[64]; int n = 0; split_lines(buf, lines, &n, 64);
			if (n) import_files(m, lines, n);
			free(buf); } }
	  const char *so = getenv("DTS_SEED_OUT");
	  if (so && so[0]) sset(&m->tf[TF_OUTPUT], so);
	  /* DTS_SEED_TF: 文件每行 "<tf索引> <值>" 填充任意文本字段；DTS_PAGE 选初始页；DTS_ST_ACT 自动执行码流工具动作 */
	  const char *stf = getenv("DTS_SEED_TF");
	  if (stf && stf[0]) {
		FILE *f = fopen(stf, "rb");
		if (f) { char ln[1600];
			while (fgets(ln, sizeof ln, f)) {
				int idx = 0, off = 0;
				if (sscanf(ln, "%d%n", &idx, &off) == 1 && idx >= 0 && idx < TF_COUNT) {
					char *v = ln + off; while (*v == ' ' || *v == '\t') v++;
					size_t z = strlen(v); while (z && (v[z-1] == '\r' || v[z-1] == '\n')) v[--z] = 0;
					sset(&m->tf[idx], v);
				}
			}
			fclose(f); } }
	  const char *pg = getenv("DTS_PAGE");
	  if (pg && pg[0]) m->page = atoi(pg);
	  const char *stab = getenv("DTS_ST_TAB");
	  if (stab && stab[0]) m->st_tab = atoi(stab);
	  if (getenv("DTS_EXP")) { m->bf[BF_EXP_BS] = true; m->bf[BF_EXP_DMX] = true; }
	  const char *sa = getenv("DTS_ST_ACT");
	  if (sa && sa[0]) {
		static const struct { const char *n; int a; } acts[] = {
			{"info", ACT_ST_INFO}, {"verify", ACT_ST_VERIFY}, {"split", ACT_ST_SPLIT}, {"join", ACT_ST_JOIN},
			{"trim", ACT_ST_TRIM}, {"sil", ACT_ST_SIL}, {"restripe", ACT_ST_RESTRIPE}, {"meta", ACT_ST_META},
			{"append", ACT_ST_APPEND}, {"pbr", ACT_ST_PBR}, {"raw", ACT_ST_RAW}};
		for (unsigned i = 0; i < sizeof acts / sizeof acts[0]; i++)
			if (!_stricmp(sa, acts[i].n)) stream_action(m, acts[i].a);
	  }
	  if (getenv("DTS_AUTO_START")) start_encode(m); }
}

void app_on_stop(FluxApp *app, void *user) {
	(void) app; (void) user;
	host_free(&G.enc);
	host_free(&G.tools);
}
