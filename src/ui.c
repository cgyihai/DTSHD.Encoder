#include "app.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ST XENT_FLEX_ALIGN_STRETCH
#define CEN XENT_FLEX_ALIGN_CENTER

static float cw_of(Model *m) { int w = m->win_w > 0 ? m->win_w : 1280; float c = (float) w - (m->nav_open ? 240.0f : 48.0f) - 72.0f; return c < 900.0f ? 900.0f : c; }
static FluxThemeColors const *TC(void) { return flux_theme_colors(flux_app_theme(G.app)); }

/* ---------- 基础构件 ---------- */
static XtkEl *T(XtkUi *ui, const char *s, float size, XtkFontWeight w) {
	return xtk_text(ui, s, (XtkTextDesc) {.size = size, .weight = w});
}
static XtkEl *dim(XtkUi *ui, const char *s, float size, bool wrap) {
	return xtk_text(ui, s, (XtkTextDesc) {.size = size, .color = TC()->text_secondary, .nowrap = !wrap});
}
static XtkEl *tip(XtkUi *ui, XtkEl *el, const Model *m, const char *key) {
	if (!m->bf[BF_TIPS] || !key) return el;
	const char *t = L(key);
	return strcmp(t, key) ? xtk_tooltip(ui, el, t) : el;
}
static XtkEl *tb(XtkUi *ui, const Model *m, const char *ph, int f) {
	return xtk_textbox(ui, ph, (XtkTextBoxDesc) {.content = tf_get(m, f), .change = xtk_msg_i(MSG_TEXT, f)});
}
static XtkEl *chk(XtkUi *ui, const Model *m, const char *label, int bf) {
	return xtk_checkbox(ui, label, (XtkToggleDesc) {.checked = m->bf[bf], .change = xtk_msg_i(MSG_BOOL, bf)});
}
static XtkEl *btn(XtkUi *ui, const char *label, int act, XtkButtonStyle st) {
	return xtk_button(ui, label, (XtkButtonDesc) {.style = st, .click = xtk_msg_i(MSG_ACT, act)});
}
static XtkEl *tgl(XtkUi *ui, const Model *m, const char *label, int bf) {
	return xtk_button(ui, label, (XtkButtonDesc) {.style = m->bf[bf] ? XTK_BUTTON_ACCENT : XTK_BUTTON_STANDARD, .click = xtk_msg_i(MSG_BOOL, bf)});
}
/* 切换按钮：点击需要翻转值 -> 通过 MSG_BOOL 且 b 取反由 view 预先计算 */
static XtkEl *tgl2(XtkUi *ui, const Model *m, const char *label, int bf) {
	XtkMsg msg = xtk_msg_i(MSG_BOOL, bf);
	msg.b = !m->bf[bf];
	return xtk_button(ui, label, (XtkButtonDesc) {.style = m->bf[bf] ? XTK_BUTTON_ACCENT : XTK_BUTTON_STANDARD, .click = msg});
}
static XtkEl *colored_btn(XtkUi *ui, const char *label, int act, uint32_t bg) {
	/* 必须用 STANDARD：fluxent 对 ACCENT 按钮忽略用户背景色（flux_button_record.c apply_user_background） */
	XtkEl *b = xtk_button(ui, label, (XtkButtonDesc) {.style = XTK_BUTTON_STANDARD, .click = xtk_msg_i(MSG_ACT, act)});
	return xtk_style(ui, b, &(XtkStyle) {.mask = XTK_STYLE_BACKGROUND | XTK_STYLE_CORNER_RADIUS, .background = xtk_color_hex(bg), .corner_radius = 4});
}
static XtkEl *combo(XtkUi *ui, char const *const *items, int n, int sel_id, int sel) {
	return xtk_combo(ui, NULL, (XtkComboDesc) {.items = items, .nitem = n, .sel = sel, .select = xtk_msg(MSG_SEL_BASE + sel_id)});
}
static XtkEl *row(XtkUi *ui, float gap, XtkEl *kids[]) { return xtk_row(ui, (XtkStackDesc) {.gap = gap, .align = CEN}, kids); }
static XtkEl *rowtop(XtkUi *ui, float gap, XtkEl *kids[]) { return xtk_row(ui, (XtkStackDesc) {.gap = gap, .align = XENT_FLEX_ALIGN_START}, kids); }
static XtkEl *col(XtkUi *ui, float gap, XtkEl *kids[]) { return xtk_column(ui, (XtkStackDesc) {.gap = gap, .align = ST}, kids); }
static XtkEl *wrap(XtkUi *ui, float gap, XtkEl *kids[]) { return xtk_row(ui, (XtkStackDesc) {.gap = gap, .align = CEN, .wrap = XENT_FLEX_WRAP}, kids); }
static XtkEl *card(XtkUi *ui, float gap, XtkEl *kids[]) { return xtk_card(ui, (XtkStackDesc) {.padding = {20, 20, 20, 20}, .gap = gap, .align = ST, .justify = XENT_FLEX_JUSTIFY_START, .fill = true}, kids); }
static XtkEl *sz(XtkEl *e, float w, float h) { return xtk_sized(e, w, h); }
static XtkEl *gr(XtkEl *e, float g) { return xtk_grow(e, g); }

static XtkEl *box(XtkUi *ui, const char *txt, float w) {
	FluxThemeColors const *c = TC();
	XtkEl *t = xtk_text(ui, txt, (XtkTextDesc) {.size = 14, .align = XTK_TEXT_CENTER, .nowrap = true});
	XtkEl *cc = xtk_column(ui, (XtkStackDesc) {.align = CEN, .justify = XENT_FLEX_JUSTIFY_CENTER}, xtk_kids(t));
	return xtk_style(ui, sz(cc, w, 32), &(XtkStyle) {.mask = XTK_STYLE_BACKGROUND | XTK_STYLE_BORDER_COLOR | XTK_STYLE_BORDER_WIDTH | XTK_STYLE_CORNER_RADIUS,
	                                                   .background = c->ctrl_fill_default, .border_color = c->ctrl_stroke_default, .border_width = 1, .corner_radius = 6});
}

/* ---------- 静态选项数组 ---------- */
static char const *g_layouts[LAYOUT_COUNT], *g_rates[6], *g_bws[2], *g_cores[6], *g_dials[31];
static char g_rate_s[6][12], g_core_s[6][12], g_dial_s[31][28], g_bw_s[2][6];
static bool g_inited;
static void init_static(void) {
	if (g_inited) return;
	g_inited = true;
	for (int i = 0; i < LAYOUT_COUNT; i++) g_layouts[i] = kLayouts[i].display;
	for (int i = 0; i < 6; i++) { snprintf(g_rate_s[i], 12, "%d", kSampleRates[i]); g_rates[i] = g_rate_s[i]; snprintf(g_core_s[i], 12, "%d", kCoreBitRates[i]); g_cores[i] = g_core_s[i]; }
	for (int i = 0; i < 2; i++) { snprintf(g_bw_s[i], 6, "%d", kBitWidths[i]); g_bws[i] = g_bw_s[i]; }
	for (int i = 0; i < 31; i++) { if (i == 0) strcpy(g_dial_s[i], "-31 dBFS (No Atten.)"); else snprintf(g_dial_s[i], 28, "%d dBFS", -31 + i); g_dials[i] = g_dial_s[i]; }
}
static char const *const kFpsStream[] = {"23.976", "24", "25", "29.97", "29.97 Drop", "30"};

/* ---------- 推子 ---------- */
static XtkEl *fader(XtkUi *ui, const Model *m, const char *cap, int f, float mn, float mx) {
	const char *v = tf_get(m, f);
	float val = (!_stricmp(v, "INF") || !_stricmp(v, "-INF")) ? mn : (float) atof(v);
	if (val < mn) val = mn;
	if (val > mx) val = mx;
	XtkEl *sl = xtk_slider(ui, (XtkSliderDesc) {.min = mn, .max = mx, .value = val, .step = 0.5f, .small_change = 0.5f, .large_change = 3, .tick = 12,
	                                            .tick_placement = XTK_TICK_OUTSIDE, .vertical = true, .change = xtk_msg_i(MSG_FADER, f)});
	XtkEl *t = xtk_text(ui, cap, (XtkTextDesc) {.size = 12, .weight = XTK_FONT_SEMI_BOLD, .align = XTK_TEXT_CENTER});
	XtkEl *c = xtk_column(ui, (XtkStackDesc) {.gap = 4, .align = CEN}, xtk_kids(t, sz(sl, NAN, 150), sz(tb(ui, m, NULL, f), 62, NAN)));
	return sz(c, 64, NAN);
}
static XtkEl *fader_scale(XtkUi *ui) {
	static const char *lbl[] = {"+12", "0", "-12", "-24", "-36", "-48"};
	XtkEl **k = xtk_children_alloc(ui, 8);
	for (int i = 0; i < 6; i++) k[i] = sz(xtk_text(ui, lbl[i], (XtkTextDesc) {.size = 11, .align = XTK_TEXT_RIGHT, .color = TC()->text_secondary}), 40, 25);
	k[6] = NULL;
	XtkEl *c = xtk_column(ui, (XtkStackDesc) {.gap = 0, .align = ST}, k);
	return sz(xtk_column(ui, (XtkStackDesc) {.gap = 4, .align = ST}, xtk_kids(xtk_text(ui, "dB", (XtkTextDesc) {.size = 12, .weight = XTK_FONT_SEMI_BOLD, .align = XTK_TEXT_CENTER}), c)), 44, NAN);
}

/* ---------- 扬声器布局图示 ---------- */
static bool spk_pos(const char *l, int *r, int *c) {
	static const struct { const char *n; int r, c; } p[] = {{"L", 0, 0}, {"C", 0, 1}, {"R", 0, 2}, {"Lw", 1, 0}, {"Rw", 1, 2}, {"Ls", 2, 0}, {"Rs", 2, 2}, {"Lss", 2, 0}, {"Rss", 2, 2},
	                                                         {"LFE", 2, 1}, {"Lsr", 3, 0}, {"Rsr", 3, 2}, {"Lrs", 3, 0}, {"Rrs", 3, 2}, {"Lb", 3, 0}, {"Rb", 3, 2}, {"Cs", 3, 1}, {"S", 3, 1},
	                                                         {"Lh", 1, 0}, {"Rh", 1, 2}, {"Lhs", 1, 0}, {"Rhs", 1, 2}, {"Ch", 1, 1}, {"Oh", 1, 1}};
	for (size_t i = 0; i < sizeof p / sizeof p[0]; i++) if (!strcmp(p[i].n, l)) { *r = p[i].r; *c = p[i].c; return true; }
	return false;
}
static XtkEl *speaker_layout(XtkUi *ui, const Model *m) {
	char lab[12][8];
	int n = layout_channels(m, lab);
	const char *grid[4][3] = {{0}};
	char extras[96] = "";
	for (int i = 0; i < n; i++) {
		int r, c;
		if (spk_pos(lab[i], &r, &c)) grid[r][c] = lab[i];
		else { if (extras[0]) strcat(extras, " · "); strcat(extras, lab[i]); }
	}
	XtkEl **rows = xtk_children_alloc(ui, 6);
	int nr = 0;
	for (int r = 0; r < 4; r++) {
		if (!grid[r][0] && !grid[r][1] && !grid[r][2]) continue; /* DTS-HD: skip empty rows - no blank bands */
		XtkEl **cells = xtk_children_alloc(ui, 4);
		for (int c = 0; c < 3; c++) {
			XtkEl *inner = NULL;
			if (grid[r][c]) {
				bool lfe = !strcmp(grid[r][c], "LFE");
				XtkEl *t = xtk_text(ui, grid[r][c], (XtkTextDesc) {.size = 10, .weight = XTK_FONT_SEMI_BOLD, .align = XTK_TEXT_CENTER, .color = xtk_color_hex(0x202020), .nowrap = true});
				XtkEl *cc = xtk_column(ui, (XtkStackDesc) {.align = CEN, .justify = XENT_FLEX_JUSTIFY_CENTER}, xtk_kids(t));
				inner = xtk_style(ui, sz(cc, 22, 22), &(XtkStyle) {.mask = XTK_STYLE_BACKGROUND | XTK_STYLE_CORNER_RADIUS, .background = xtk_color_hex(lfe ? 0xC88612 : 0xF5A623), .corner_radius = 5});
			} else inner = sz(xtk_spacer(ui), 22, 22);
			cells[c] = sz(xtk_column(ui, (XtkStackDesc) {.align = CEN, .justify = XENT_FLEX_JUSTIFY_CENTER}, xtk_kids(inner)), 30, 25);
		}
		cells[3] = NULL;
		rows[nr++] = xtk_row(ui, (XtkStackDesc) {.justify = XENT_FLEX_JUSTIFY_SPACE_BETWEEN, .align = CEN}, cells);
	}
	rows[nr] = extras[0] ? sz(xtk_text(ui, xtk_strdup(ui, extras), (XtkTextDesc) {.size = 11, .color = xtk_color_hex(0xF5A623), .align = XTK_TEXT_CENTER}), 104, 14) : NULL;
	rows[nr + 1] = NULL;
	FluxThemeColors const *c = TC();
	XtkEl *colm = xtk_column(ui, (XtkStackDesc) {.padding = {7, 7, 7, 7}, .gap = 2, .align = ST, .justify = XENT_FLEX_JUSTIFY_SPACE_BETWEEN}, rows);
	float dh = 14.0f + nr * 25.0f + (nr - 1) * 2.0f + (extras[0] ? 16.0f : 0.0f); /* DTS-HD: compact height fits visible rows */
	return xtk_style(ui, sz(colm, 104, dh), &(XtkStyle) {.mask = XTK_STYLE_BACKGROUND | XTK_STYLE_BORDER_COLOR | XTK_STYLE_BORDER_WIDTH | XTK_STYLE_CORNER_RADIUS,
	                                                       .background = c->card_bg_default, .border_color = c->card_stroke_default, .border_width = 1, .corner_radius = 12});
}

/* ---------- 引擎状态行 ---------- */
static XtkEl *status_row(XtkUi *ui, int state, const char *text) {
	XtkEl *icon;
	XtkColor col;
	if (state == 2) { icon = xtk_text(ui, "✓", (XtkTextDesc) {.size = 16, .weight = XTK_FONT_BOLD, .color = xtk_color_hex(0x2E8B57)}); col = xtk_color_hex(0x2E8B57); }
	else if (state == 1) { icon = sz(xtk_progressring(ui, (XtkProgressDesc) {.indeterminate = true}), 16, 16); col = xtk_color_hex(0xDAA520); }
	else { icon = xtk_text(ui, "✗", (XtkTextDesc) {.size = 16, .weight = XTK_FONT_BOLD, .color = xtk_color_hex(0xFF4500)}); col = xtk_color_hex(0xFF4500); }
	return row(ui, 8, xtk_kids(icon, xtk_text(ui, text, (XtkTextDesc) {.size = 14, .color = col})));
}

static XtkEl *page_title(XtkUi *ui, const char *title, const char *sub, XtkEl *status) {
	(void) sub;
	return sz(col(ui, 2, xtk_kids(T(ui, title, 28, XTK_FONT_SEMI_BOLD), status ? xtk_margin(status, (XentInsets) {0, 4, 0, 0}) : xtk_text(ui, " ", (XtkTextDesc) {.size = 12, .nowrap = true}))), NAN, 68);
}

/* ---------- 编码页 ---------- */
static XtkEl *hdim(XtkUi *ui, char const *t, float w) {
	return sz(xtk_text(ui, t, (XtkTextDesc) {.size = 12, .color = TC()->text_secondary, .align = XTK_TEXT_CENTER, .nowrap = true}), w, NAN);
}
/* header aligned exactly over the row columns: label + file textbox + ch/bw/fs/dur boxes + browse */
static XtkEl *chan_header(XtkUi *ui, const Model *m, float first) {
	float tbw = cw_of(m) * 0.60f - 456.0f;
	return row(ui, 6, xtk_kids(sz(xtk_text(ui, "", (XtkTextDesc) {.size = 12}), first, NAN), hdim(ui, L("Lang.T6"), tbw), hdim(ui, L("Lang.T7"), 52),
	                           hdim(ui, L("Lang.T8"), 56), hdim(ui, L("Lang.T9"), 72), hdim(ui, L("Lang.T10"), 96), sz(xtk_text(ui, "", (XtkTextDesc) {.size = 12}), 64, NAN)));
}

static XtkEl *input_card(XtkUi *ui, const Model *m) {
	char lab[12][8];
	int nl = layout_channels(m, lab);
	XtkEl *mode = wrap(ui, 8, xtk_kids(
		sz(tip(ui, xtk_radio(ui, L("Lang.T1"), (XtkToggleDesc) {.checked = m->bf[BF_SINGLE], .change = xtk_msg_i(MSG_RADIO_MODE, 1)}), m, "Tip.SingleMode"), 120, NAN),
		sz(tip(ui, xtk_radio(ui, L("Lang.T2"), (XtkToggleDesc) {.checked = !m->bf[BF_SINGLE], .change = xtk_msg_i(MSG_RADIO_MODE, 0)}), m, "Tip.SplitMode"), 190, NAN),
		sz(tip(ui, chk(ui, m, L("Lang.Encode.AutoDetectLayout"), BF_AUTODETECT), m, "Tip.AutoDetectLayout"), 170, NAN)));
	float lcombo = cw_of(m) * 0.60f - 418.0f;
	if (lcombo < 180.0f) lcombo = 180.0f;
	XtkEl *layrow = row(ui, 8, xtk_kids(sz(xtk_text(ui, L("Lang.T3"), (XtkTextDesc) {.size = 14}), 80, NAN),
		sz(tip(ui, combo(ui, g_layouts, LAYOUT_COUNT, SF_LAYOUT, m->sf[SF_LAYOUT]), m, "Tip.Layout"), lcombo, NAN),
		tip(ui, btn(ui, L("Lang.T4"), ACT_CLEARALL, XTK_BUTTON_STANDARD), m, "Tip.ClearAll")));
	XtkEl *left = col(ui, 10, xtk_kids(T(ui, L("Lang.Encode.SectionInputOutput"), 16, XTK_FONT_SEMI_BOLD), mode, layrow));
	XtkEl *right = col(ui, 6, xtk_kids(sz(xtk_text(ui, L("Lang.T5"), (XtkTextDesc) {.size = 12, .color = TC()->text_secondary, .align = XTK_TEXT_CENTER, .nowrap = true}), 118, NAN), tip(ui, speaker_layout(ui, m), m, "Tip.SpeakerLayout")));
	XtkEl *head = rowtop(ui, 24, xtk_kids(gr(left, 1.0f), right));

	XtkEl *body;
	if (m->bf[BF_SINGLE]) {
		XtkEl *r = row(ui, 6, xtk_kids(sz(xtk_text(ui, L("Lang.T62"), (XtkTextDesc) {.size = 14}), 32, NAN),
			sz(tip(ui, tb(ui, m, L("Lang.T11"), TF_SINGLE), m, "Tip.SingleFile"), cw_of(m) * 0.60f - 456.0f, NAN),
			sz(box(ui, m->single.ch, 52), 52, 32), sz(box(ui, m->single.bw, 56), 56, 32), sz(box(ui, m->single.fs, 72), 72, 32), sz(box(ui, m->single.dur, 96), 96, 32),
			sz(tip(ui, btn(ui, L("Lang.Common.Browse"), ACT_BROWSE_SINGLE, XTK_BUTTON_STANDARD), m, "Tip.Browse"), 64, NAN)));
		body = col(ui, 8, xtk_kids(chan_header(ui, m, 32), r));
	} else {
		XtkEl **rows = xtk_children_alloc(ui, nl + 2);
		rows[0] = chan_header(ui, m, 32);
		for (int i = 0; i < nl; i++) {
			char alias[600];
			rec_describe_aliases(lab[i], alias, sizeof alias);
			XtkEl *label = sz(xtk_text(ui, xtk_strdup(ui, lab[i]), (XtkTextDesc) {.size = 14}), 32, NAN);
			if (m->bf[BF_TIPS]) label = xtk_tooltip(ui, label, xtk_fmt(ui, "%s\n%s", L("Tip.ChannelAliases"), alias));
			rows[i + 1] = row(ui, 6, xtk_kids(label, sz(tb(ui, m, L("Lang.T17"), TF_CH0 + i), cw_of(m) * 0.60f - 456.0f, NAN),
				sz(box(ui, m->row[i].ch, 52), 52, 32), sz(box(ui, m->row[i].bw, 56), 56, 32), sz(box(ui, m->row[i].fs, 72), 72, 32), sz(box(ui, m->row[i].dur, 96), 96, 32),
				sz(tip(ui, btn(ui, L("Lang.Common.Browse"), ACT_BROWSE_CH + i, XTK_BUTTON_STANDARD), m, "Tip.BrowseChannel"), 64, NAN)));
		}
		rows[nl + 1] = NULL;
		body = col(ui, 8, rows);
	}
	/* output row: textbox fills the whole width up to the browse button (which aligns
	   pixel-perfectly with the channel-row browse buttons at the right edge) */
	XtkEl *out = row(ui, 6, xtk_kids(sz(xtk_text(ui, L("Lang.T18"), (XtkTextDesc) {.size = 14}), 32, NAN), sz(tip(ui, tb(ui, m, "D:\\out\\title.dtshd", TF_OUTPUT), m, "Tip.Output"), cw_of(m) * 0.60f - 156.0f, NAN),
		sz(tip(ui, btn(ui, L("Lang.Common.Browse"), ACT_BROWSE_OUT, XTK_BUTTON_STANDARD), m, "Tip.BrowseSave"), 64, NAN)));
	XtkEl *c = card(ui, 12, xtk_kids(head, body, xtk_margin(out, (XentInsets) {0, 8, 0, 0})));
	return xtk_dragdrop(ui, (XtkDragDropDesc) {.drop = XTK_DROP_COPY, .drop_files = xtk_msg(MSG_DROP)}, c);
}

static XtkEl *labeled(XtkUi *ui, const char *label, XtkEl *ctl) { return col(ui, 4, xtk_kids(dim(ui, label, 12, false), ctl)); }

static XtkEl *enc_settings_card(XtkUi *ui, const Model *m) {
	XtkEl *r1 = row(ui, 10, xtk_kids(
		gr(labeled(ui, L("Lang.T19"), tip(ui, combo(ui, kDestFormats, 5, SF_DEST, m->sf[SF_DEST]), m, "Tip.DestFormat")), 1),
		gr(labeled(ui, L("Lang.T20"), tip(ui, combo(ui, kStreamTypes, 6, SF_STREAM, m->sf[SF_STREAM]), m, "Tip.StreamType")), 1),
		gr(labeled(ui, L("Lang.T21"), tip(ui, combo(ui, kEncodeTypes, 4, SF_ENCTYPE, m->sf[SF_ENCTYPE]), m, "Tip.EncodeType")), 1)));
	XtkEl *r2 = row(ui, 10, xtk_kids(
		gr(labeled(ui, L("Lang.T22"), tip(ui, combo(ui, g_rates, 6, SF_RATE, m->sf[SF_RATE]), m, "Tip.SampleRate")), 1),
		gr(labeled(ui, L("Lang.T8"), tip(ui, combo(ui, g_bws, 2, SF_BW, m->sf[SF_BW]), m, "Tip.BitWidth")), 1),
		gr(labeled(ui, L("Lang.T23"), tip(ui, combo(ui, g_cores, 6, SF_CORE, m->sf[SF_CORE]), m, "Tip.CoreBitRate")), 1)));
	XtkEl *dn = row(ui, 10, xtk_kids(xtk_text(ui, L("Lang.T24"), (XtkTextDesc) {.size = 14}), sz(tip(ui, combo(ui, g_dials, 31, SF_DIAL, m->sf[SF_DIAL]), m, "Tip.DialNorm"), 190, NAN)));
	XtkEl *tg = row(ui, 10, xtk_kids(tip(ui, tgl2(ui, m, "96/24 Core", BF_9624), m, "Tip.Core9624"), tip(ui, tgl2(ui, m, "Rear Ch. -3dB", BF_ATTEN), m, "Tip.RearAtten"),
		tip(ui, tgl2(ui, m, "ES Phase Shift", BF_ESPHASE), m, "Tip.EsPhase"), tip(ui, tgl2(ui, m, "ES Pre-Mixed", BF_PREMIX), m, "Tip.EsPremixed")));
	return card(ui, 12, xtk_kids(T(ui, L("Lang.Encode.SectionEncodeSettings"), 16, XTK_FONT_SEMI_BOLD), r1, r2, dn, tg));
}

static XtkEl *timecode_card(XtkUi *ui, const Model *m) {
	XtkEl *r1 = row(ui, 10, xtk_kids(gr(labeled(ui, L("Lang.T25"), tip(ui, combo(ui, kFrameRates, 7, SF_FRAMERATE, m->sf[SF_FRAMERATE]), m, "Tip.FrameRate")), 1),
		gr(labeled(ui, L("Lang.T26"), tip(ui, tb(ui, m, NULL, TF_START), m, "Tip.StartTime")), 1), gr(labeled(ui, L("Lang.T27"), tip(ui, tb(ui, m, NULL, TF_END), m, "Tip.EndTime")), 1)));
	XtkEl *r2 = row(ui, 10, xtk_kids(gr(sz(xtk_column(ui, (XtkStackDesc) {.justify = XENT_FLEX_JUSTIFY_END, .align = XENT_FLEX_ALIGN_START}, xtk_kids(tip(ui, chk(ui, m, L("Lang.T28"), BF_ENTIRE), m, "Tip.EncodeEntire"))), NAN, 50), 1),
		gr(labeled(ui, L("Lang.T29"), tip(ui, tb(ui, m, NULL, TF_FROM), m, "Tip.EncodeFrom")), 1), gr(labeled(ui, L("Lang.T30"), tip(ui, tb(ui, m, NULL, TF_TO), m, "Tip.EncodeTo")), 1)));
	XtkEl *r3 = row(ui, 10, xtk_kids(gr(tip(ui, chk(ui, m, L("Lang.T31"), BF_USEREF), m, "Tip.RefTc"), 1), gr(labeled(ui, L("Lang.T32"), tip(ui, tb(ui, m, NULL, TF_REF), m, "Tip.Timecode")), 1), gr(sz(xtk_spacer(ui), NAN, 1), 1)));
	return card(ui, 10, xtk_kids(T(ui, L("Lang.Encode.SectionTimecode"), 16, XTK_FONT_SEMI_BOLD), r1, r2, r3));
}

static XtkEl *labeled_small(XtkUi *ui, const Model *m, const char *name, float lw, int f) {
	return row(ui, 4, xtk_kids(sz(xtk_text(ui, name, (XtkTextDesc) {.size = 14}), lw, NAN), sz(tb(ui, m, NULL, f), 62, NAN)));
}

static XtkEl *bitstream_expander(XtkUi *ui, const Model *m) {
	XtkEl *pa = col(ui, 6, xtk_kids(T(ui, L("Lang.T33"), 14, XTK_FONT_SEMI_BOLD), tip(ui, chk(ui, m, L("Lang.T34"), BF_USEPA), m, "Tip.PrimaryAtten"),
		row(ui, 10, xtk_kids(fader(ui, m, "Primary", TF_PRIMARY, -60, 40),
			col(ui, 6, xtk_kids(col(ui, 2, xtk_kids(xtk_text(ui, "Fade Down", (XtkTextDesc) {.size = 12}), sz(combo(ui, kPaFades, 9, SF_FADE_DN, m->sf[SF_FADE_DN]), 96, NAN))),
				col(ui, 2, xtk_kids(xtk_text(ui, "Fade Up", (XtkTextDesc) {.size = 12}), sz(combo(ui, kPaFades, 9, SF_FADE_UP, m->sf[SF_FADE_UP]), 96, NAN)))))))));
	XtkEl *mono = col(ui, 6, xtk_kids(T(ui, L("Lang.T35"), 14, XTK_FONT_SEMI_BOLD), row(ui, 8, xtk_kids(fader(ui, m, "L", TF_MONO_L, -60, 12), fader(ui, m, "R", TF_MONO_R, -60, 12),
		fader(ui, m, "C", TF_MONO_C, -60, 12), fader(ui, m, "Ls", TF_MONO_LS, -60, 12), fader(ui, m, "Rs", TF_MONO_RS, -60, 12)))));
	XtkEl *faders = rowtop(ui, 24, xtk_kids(pa, mono));
	XtkEl *a1 = wrap(ui, 16, xtk_kids(sz(tip(ui, chk(ui, m, L("Lang.T36"), BF_AAF), m, "Tip.EmbedAaf"), 150, NAN), sz(dim(ui, L("Lang.T37"), 14, false), 96, NAN),
		sz(xtk_radio(ui, "Unison", (XtkToggleDesc) {.checked = !m->bf[BF_AAFINDEP], .change = xtk_msg_i(MSG_BOOL, BF_AAFINDEP | 0x4000)}), 90, NAN),
		sz(xtk_radio(ui, "Independent", (XtkToggleDesc) {.checked = m->bf[BF_AAFINDEP], .change = xtk_msg_i(MSG_BOOL, BF_AAFINDEP)}), 120, NAN)));
	XtkEl *a2 = row(ui, 8, xtk_kids(sz(xtk_text(ui, L("Lang.T38"), (XtkTextDesc) {.size = 14, .nowrap = true}), 76, NAN), sz(tip(ui, tb(ui, m, NULL, TF_AAF_FILE), m, "Tip.AafFile"), 330, NAN), tip(ui, btn(ui, L("Lang.Common.Browse"), ACT_BROWSE_AAF, XTK_BUTTON_STANDARD), m, "Tip.Browse")));
	XtkEl *a3 = wrap(ui, 10, xtk_kids(labeled_small(ui, m, "Unison", 48, TF_AAF_UNI), labeled_small(ui, m, "LF", 22, TF_AAF_LF), labeled_small(ui, m, "RF", 22, TF_AAF_RF), labeled_small(ui, m, "C", 22, TF_AAF_C),
		labeled_small(ui, m, "LFE", 28, TF_AAF_LFE), labeled_small(ui, m, "LS", 22, TF_AAF_LS), labeled_small(ui, m, "RS", 22, TF_AAF_RS)));
	XtkEl *a4 = wrap(ui, 10, xtk_kids(sz(tip(ui, chk(ui, m, L("Lang.T39"), BF_AAFPAN), m, "Tip.Panning"), 140, NAN), labeled_small(ui, m, "LF", 22, TF_PAN_LF), labeled_small(ui, m, "RF", 22, TF_PAN_RF),
		labeled_small(ui, m, "C", 22, TF_PAN_C), labeled_small(ui, m, "LS", 22, TF_PAN_LS), labeled_small(ui, m, "RS", 22, TF_PAN_RS)));
	XtkEl *s1 = wrap(ui, 16, xtk_kids(sz(tip(ui, chk(ui, m, L("Lang.T40"), BF_SEAMSINGLE), m, "Tip.SingleClip"), 170, NAN), sz(tip(ui, chk(ui, m, L("Lang.T41"), BF_SEAMCSV), m, "Tip.CsvBranch"), 150, NAN)));
	XtkEl *s2 = row(ui, 8, xtk_kids(sz(xtk_text(ui, L("Lang.T42"), (XtkTextDesc) {.size = 14, .nowrap = true}), 76, NAN), sz(tip(ui, tb(ui, m, NULL, TF_CSV), m, "Tip.CsvFile"), 330, NAN), tip(ui, btn(ui, L("Lang.Common.Browse"), ACT_BROWSE_CSV, XTK_BUTTON_STANDARD), m, "Tip.Browse")));
	XtkEl *s3 = wrap(ui, 16, xtk_kids(sz(tip(ui, chk(ui, m, L("Lang.T43"), BF_EXPRESS), m, "Tip.ExpressDialog"), 150, NAN), sz(tip(ui, chk(ui, m, L("Lang.T44"), BF_WIDE), m, "Tip.WideRemap"), 150, NAN)));
	XtkEl *pi = col(ui, 4, xtk_kids(dim(ui, L("Lang.T45"), 12, false), sz(tip(ui, xtk_textbox(ui, L("Lang.T46"), (XtkTextBoxDesc) {.content = tf_get(m, TF_PROGINFO), .multiline = true, .change = xtk_msg_i(MSG_TEXT, TF_PROGINFO)}), m, "Tip.ProgramInfo"), NAN, 70)));
	XtkEl *bsL = col(ui, 12, xtk_kids(faders, pi));
	XtkEl *bsR = col(ui, 10, xtk_kids(col(ui, 8, xtk_kids(a1, a2, a3, a4)), s1, s2, s3));
	XtkEl *body = rowtop(ui, 32, xtk_kids(bsL, bsR));
	return xtk_expander(ui, L("Lang.Encode.SectionBitstream"), (XtkExpanderDesc) {.expanded = m->bf[BF_EXP_BS], .toggle = xtk_msg_i(MSG_BOOL, BF_EXP_BS)}, xtk_kids(xtk_margin(body, (XentInsets) {0, 8, 0, 8})));
}

static XtkEl *dmx51_group(XtkUi *ui, const Model *m, const char *name, const char *title, int ch) {
	return col(ui, 6, xtk_kids(row(ui, 2, xtk_kids(fader(ui, m, name, TF_D51 + DM51(ch, 0), -60, 12), fader(ui, m, "Lsr", TF_D51 + DM51(ch, 1), -60, 12), fader(ui, m, "Rsr", TF_D51 + DM51(ch, 2), -60, 12))),
		sz(xtk_text(ui, title, (XtkTextDesc) {.size = 14, .weight = XTK_FONT_SEMI_BOLD, .align = XTK_TEXT_CENTER}), 200, NAN)));
}
static XtkEl *dmx20_group(XtkUi *ui, const Model *m, const char *title, int a, int b) {
	return col(ui, 4, xtk_kids(xtk_text(ui, title, (XtkTextDesc) {.size = 14, .align = XTK_TEXT_CENTER}), row(ui, 10, xtk_kids(fader(ui, m, "a", TF_D20 + a, -60, 12), fader(ui, m, "b", TF_D20 + b, -60, 12)))));
}
static XtkEl *downmix_expander(XtkUi *ui, const Model *m) {
	XtkEl *h51 = wrap(ui, 12, xtk_kids(sz(T(ui, L("Lang.T47"), 14, XTK_FONT_SEMI_BOLD), 150, NAN), sz(tip(ui, chk(ui, m, L("Lang.T48"), BF_USE51), m, "Tip.Downmix51"), 90, NAN),
		sz(tip(ui, chk(ui, m, L("Lang.T49"), BF_USECUR), m, "Tip.KeepCurrent"), 180, NAN), sz(tip(ui, chk(ui, m, L("Lang.T50"), BF_LEGACY), m, "Tip.LegacyMatrix"), 180, NAN)));
	XtkEl *f51 = row(ui, 14, xtk_kids(fader_scale(ui), dmx51_group(ui, m, "L", "Downmix L", CH51_L), dmx51_group(ui, m, "R", "Downmix R", CH51_R), dmx51_group(ui, m, "C", "Downmix C", CH51_C),
		dmx51_group(ui, m, "LFE", "Downmix LFE", CH51_LFE), dmx51_group(ui, m, "Lss", "Downmix Ls", CH51_LS), dmx51_group(ui, m, "Rss", "Downmix Rs", CH51_RS)));
	XtkEl *h20 = wrap(ui, 12, xtk_kids(sz(T(ui, L("Lang.T51"), 14, XTK_FONT_SEMI_BOLD), 150, NAN), sz(tip(ui, chk(ui, m, L("Lang.T48"), BF_USE20), m, "Tip.Downmix20"), 90, NAN),
		sz(tip(ui, xtk_radio(ui, "Lo/Ro", (XtkToggleDesc) {.checked = !m->bf[BF_LTRT], .change = xtk_msg_i(MSG_BOOL, BF_LTRT | 0x4000)}), m, "Tip.LoRo"), 90, NAN),
		sz(tip(ui, xtk_radio(ui, "Lt/Rt", (XtkToggleDesc) {.checked = m->bf[BF_LTRT], .change = xtk_msg_i(MSG_BOOL, BF_LTRT)}), m, "Tip.LtRt"), 90, NAN),
		sz(tip(ui, chk(ui, m, L("Lang.T52"), BF_SATUR), m, "Tip.Saturation"), 180, NAN), sz(tip(ui, chk(ui, m, L("Lang.T53"), BF_EMBDMX), m, "Tip.EmbeddedDownmix"), 200, NAN)));
	XtkEl *f20 = row(ui, 18, xtk_kids(fader_scale(ui), dmx20_group(ui, m, "L In", DM20_LA, DM20_LB), dmx20_group(ui, m, "R In", DM20_RA, DM20_RB), dmx20_group(ui, m, "C In", DM20_CA, DM20_CB),
		dmx20_group(ui, m, "LFE In", DM20_LFEA, DM20_LFEB), dmx20_group(ui, m, "Ls In", DM20_LSA, DM20_LSB), dmx20_group(ui, m, "Rs In", DM20_RSA, DM20_RSB)));
	XtkEl *body = col(ui, 14, xtk_kids(col(ui, 8, xtk_kids(h51, xtk_scroll(ui, (XtkScrollDesc) {.y = NAN}, xtk_kids(f51)))), col(ui, 8, xtk_kids(h20, xtk_scroll(ui, (XtkScrollDesc) {.y = NAN}, xtk_kids(f20))))));
	return xtk_expander(ui, L("Lang.Encode.SectionDownmix"), (XtkExpanderDesc) {.expanded = m->bf[BF_EXP_DMX], .toggle = xtk_msg_i(MSG_BOOL, BF_EXP_DMX)}, xtk_kids(xtk_margin(body, (XentInsets) {0, 8, 0, 8})));
}

static XtkEl *action_card(XtkUi *ui, const Model *m) {
	XtkEl *acts = row(ui, 10, xtk_kids(
		tip(ui, btn(ui, L("Lang.Encode.OpenQueue"), ACT_QUEUE, XTK_BUTTON_STANDARD), m, "Tip.OpenQueue"),
		tip(ui, btn(ui, L("Lang.Encode.PreviewCfg"), ACT_PREV_CFG, XTK_BUTTON_STANDARD), m, "Tip.PreviewCfg"),
		tip(ui, btn(ui, L("Lang.Encode.PreviewCmd"), ACT_PREV_CMD, XTK_BUTTON_STANDARD), m, "Tip.PreviewCmd"),
		tip(ui, btn(ui, L("Lang.Encode.ViewLog"), ACT_VIEWLOG, XTK_BUTTON_STANDARD), m, "Tip.ViewLog"),
		gr(xtk_text(ui, "", (XtkTextDesc) {.size = 12, .nowrap = true}), 1.0f),
		tip(ui, colored_btn(ui, L("Lang.Encode.Start"), ACT_ENCODE, 0x0078D4), m, "Tip.Start"), tip(ui, colored_btn(ui, L("Lang.Encode.Stop"), ACT_ABORT, 0xE53935), m, "Tip.Stop")));
	XtkEl *pb = xtk_progress(ui, (XtkProgressDesc) {.value = m->progress, .min = 0, .max = 100, .indeterminate = m->indeterminate,
		.state = m->pstate == PS_ERROR ? XTK_PROGRESS_ERROR : XTK_PROGRESS_NORMAL});
	XtkColor pc = m->pstate == PS_DONE ? xtk_color_hex(0x2E8B57) : m->pstate == PS_ERROR ? xtk_color_hex(0xFF4500) : m->pstate == PS_WORKING ? xtk_color_hex(0x1E90FF) : TC()->text_secondary;
	XtkEl *prog = col(ui, 4, xtk_kids(xtk_text(ui, m->progress_text, (XtkTextDesc) {.size = 12, .color = pc}), sz(pb, NAN, 6)));
	return card(ui, 10, xtk_kids(acts, prog));
}

static XtkEl *dialogs(XtkUi *ui, const Model *m);

static XtkEl *page_encode(XtkUi *ui, const Model *m) {
	XtkEl *hdr = row(ui, 6, xtk_kids(gr(page_title(ui, L("Lang.Encode.Title"), L("Lang.Encode.Subtitle"), status_row(ui, m->eng_state, m->eng_text)), 1.0f),
		tip(ui, btn(ui, L("Lang.Encode.ResetDefaults"), ACT_RESET, XTK_BUTTON_STANDARD), m, "Tip.ResetDefaults"), tip(ui, btn(ui, L("Lang.Encode.LoadSettings"), ACT_LOAD, XTK_BUTTON_STANDARD), m, "Tip.LoadSettings"),
		tip(ui, btn(ui, L("Lang.Encode.SaveSettings"), ACT_SAVE, XTK_BUTTON_STANDARD), m, "Tip.SaveSettings"), tip(ui, btn(ui, L("Lang.Encode.SaveSettingsAs"), ACT_SAVEAS, XTK_BUTTON_STANDARD), m, "Tip.SaveSettingsAs")));
	XtkEl *fill = xtk_text(ui, "", (XtkTextDesc) {.size = 12, .nowrap = true});
	XtkEl *hdr2 = xtk_row(ui, (XtkStackDesc) {.gap = 6, .align = XENT_FLEX_ALIGN_START}, xtk_kids(page_title(ui, L("Lang.Encode.Title"), NULL, status_row(ui, m->eng_state, m->eng_text)), gr(fill, 1.0f),
		tip(ui, btn(ui, L("Lang.Encode.ResetDefaults"), ACT_RESET, XTK_BUTTON_STANDARD), m, "Tip.ResetDefaults"), tip(ui, btn(ui, L("Lang.Encode.LoadSettings"), ACT_LOAD, XTK_BUTTON_STANDARD), m, "Tip.LoadSettings"),
		tip(ui, btn(ui, L("Lang.Encode.SaveSettings"), ACT_SAVE, XTK_BUTTON_STANDARD), m, "Tip.SaveSettings"), tip(ui, btn(ui, L("Lang.Encode.SaveSettingsAs"), ACT_SAVEAS, XTK_BUTTON_STANDARD), m, "Tip.SaveSettingsAs")));
	(void) hdr;
	XtkEl *cols = xtk_row(ui, (XtkStackDesc) {.gap = 12, .align = XENT_FLEX_ALIGN_START}, xtk_kids(sz(input_card(ui, m), cw_of(m) * 0.60f, NAN), gr(col(ui, 12, xtk_kids(enc_settings_card(ui, m), timecode_card(ui, m))), 1.0f)));
	XtkEl *c = xtk_column(ui, (XtkStackDesc) {.padding = {32, 12, 32, 24}, .gap = 12, .align = ST, .fill = true},
		xtk_kids(hdr2, cols, bitstream_expander(ui, m), downmix_expander(ui, m), action_card(ui, m), dialogs(ui, m)));
	return xtk_scroll(ui, (XtkScrollDesc) {0}, xtk_kids(c));
}

/* ---------- 对话框 ---------- */
static XtkEl *queue_list(XtkUi *ui, const Model *m, int *pn) {
	EncodeJob jobs[MAX_JOBS];
	int n = jq_snapshot(&G.q, jobs, MAX_JOBS);
	XtkEl **rows = xtk_children_alloc(ui, n + 3);
	rows[0] = row(ui, 8, xtk_kids(sz(xtk_spacer(ui), 24, 1), sz(dim(ui, "文件", 12, false), 200, NAN), gr(dim(ui, "进度", 12, false), 1), sz(dim(ui, "状态", 12, false), 110, NAN)));
	for (int i = 0; i < n; i++) {
		EncodeJob *j = &jobs[i];
		bool inprog = strstr(j->status, "编码") || strstr(j->status, "PBR") || strstr(j->status, "MD5");
		rows[i + 1] = row(ui, 8, xtk_kids(
			sz(xtk_radio(ui, "", (XtkToggleDesc) {.checked = m->sel_job == j->handle, .change = xtk_msg_i(MSG_JOB_SEL, j->handle)}), 24, NAN),
			sz(xtk_text(ui, xtk_strdup(ui, j->name), (XtkTextDesc) {.size = 14, .nowrap = true, .trim = XTK_TRIM_CHAR_ELLIPSIS}), 200, NAN),
			gr(inprog ? xtk_progress(ui, (XtkProgressDesc) {.value = (float) j->percent, .max = 100}) : xtk_spacer(ui), 1),
			sz(xtk_text(ui, xtk_strdup(ui, j->status), (XtkTextDesc) {.size = 12, .nowrap = true}), 110, NAN)));
	}
	rows[n + 1] = NULL;
	*pn = n;
	return gr(xtk_scroll(ui, (XtkScrollDesc) {0}, xtk_kids(col(ui, 6, rows))), 1);
}
static XtkEl *dialogs(XtkUi *ui, const Model *m) {
	if (m->dialog == DLG_NONE) return xtk_spacer(ui);
	XtkDialogDesc d = {.open = true, .close = m->dialog == DLG_CONFIRM ? "取消" : (m->dialog == DLG_INFO ? NULL : "关闭"), .result = xtk_msg(MSG_DLG), .w = 420, .contenth = 80};
	XtkEl *content;
	{
		d.primary = "确定";
		content = xtk_text(ui, m->dlg_text ? m->dlg_text : "", (XtkTextDesc) {.size = 14});
		int lines = 1;
		for (const char *p = m->dlg_text ? m->dlg_text : ""; *p; p++) if (*p == '\n') lines++;
		d.contenth = 40 + lines * 22.0f;
		if (d.contenth > 300) d.contenth = 300;
	}
	return xtk_dialog(ui, m->dlg_title, d, xtk_kids(content));
}

/* ---------- StreamTools 页 ---------- */
static XtkEl *fr(XtkUi *ui, const Model *m, const char *label, int f, int act_open, int act_save, const char *ph, const char *tipk) {
	XtkEl *b = NULL;
	if (act_open) b = xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_BROWSE, f)});
	else if (act_save) b = xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_BROWSE_SAVE, f)});
	return row(ui, 10, xtk_kids(sz(xtk_text(ui, label, (XtkTextDesc) {.size = 14}), 80, NAN), gr(tip(ui, tb(ui, m, ph, f), m, tipk), 1), b ? tip(ui, b, m, act_save ? "Tip.BrowseSave" : "Tip.Browse") : sz(xtk_spacer(ui), 1, 1)));
}
static XtkEl *tcrow(XtkUi *ui, const Model *m, const char *l1, int f1, const char *l2, int f2) {
	return row(ui, 10, xtk_kids(sz(xtk_text(ui, l1, (XtkTextDesc) {.size = 14}), 80, NAN), sz(tip(ui, tb(ui, m, NULL, f1), m, "Tip.Timecode"), 150, NAN),
		l2 ? xtk_text(ui, l2, (XtkTextDesc) {.size = 14}) : sz(xtk_spacer(ui), 1, 1), l2 ? sz(tip(ui, tb(ui, m, NULL, f2), m, "Tip.Timecode"), 150, NAN) : sz(xtk_spacer(ui), 1, 1)));
}
static XtkEl *go(XtkUi *ui, const char *label, int act) { return btn(ui, label, act, XTK_BUTTON_ACCENT); }

static XtkEl *st_tab_body(XtkUi *ui, const Model *m) {
	switch (m->st_tab) {
	case 0: return card(ui, 10, xtk_kids(T(ui, L("Lang.T55"), 14, XTK_FONT_SEMI_BOLD), row(ui, 10, xtk_kids(gr(tb(ui, m, L("Lang.T56"), TF_INFO_FILE), 1), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_BROWSE, TF_INFO_FILE)}), go(ui, L("Lang.T57"), ACT_ST_INFO)))));
	case 1: return card(ui, 10, xtk_kids(T(ui, L("Lang.T59"), 14, XTK_FONT_SEMI_BOLD), row(ui, 10, xtk_kids(gr(tb(ui, m, L("Lang.T56"), TF_VERIFY_FILE), 1), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_BROWSE, TF_VERIFY_FILE)}), go(ui, L("Lang.T58"), ACT_ST_VERIFY)))));
	case 2: return card(ui, 10, xtk_kids(T(ui, L("Lang.T61"), 14, XTK_FONT_SEMI_BOLD), fr(ui, m, L("Lang.T62"), TF_SPLIT_IN, 1, 0, ".dtshd", NULL), tcrow(ui, m, L("Lang.T63"), TF_SPLIT_TC, NULL, 0),
		fr(ui, m, L("Lang.T64"), TF_SPLIT_O1, 0, 1, "part1.dtshd", NULL), fr(ui, m, L("Lang.T65"), TF_SPLIT_O2, 0, 1, "part2.dtshd", NULL), xtk_align(go(ui, L("Lang.T60"), ACT_ST_SPLIT), XENT_FLEX_ALIGN_START)));
	case 3: return card(ui, 10, xtk_kids(T(ui, L("Lang.T67"), 14, XTK_FONT_SEMI_BOLD), fr(ui, m, L("Lang.T68"), TF_JOIN_1, 1, 0, NULL, NULL), fr(ui, m, L("Lang.T69"), TF_JOIN_2, 1, 0, NULL, NULL),
		fr(ui, m, L("Lang.T18"), TF_JOIN_OUT, 0, 1, "joined.dtshd", NULL), xtk_align(go(ui, L("Lang.T66"), ACT_ST_JOIN), XENT_FLEX_ALIGN_START)));
	case 4: return card(ui, 10, xtk_kids(T(ui, L("Lang.T71"), 14, XTK_FONT_SEMI_BOLD), fr(ui, m, L("Lang.T62"), TF_TRIM_IN, 1, 0, NULL, NULL), tcrow(ui, m, L("Lang.T72"), TF_TRIM_S, L("Lang.T73"), TF_TRIM_E),
		fr(ui, m, L("Lang.T18"), TF_TRIM_OUT, 0, 1, "trimmed.dtshd", NULL), xtk_align(go(ui, L("Lang.T70"), ACT_ST_TRIM), XENT_FLEX_ALIGN_START)));
	case 5: return card(ui, 10, xtk_kids(T(ui, L("Lang.T75"), 14, XTK_FONT_SEMI_BOLD), fr(ui, m, L("Lang.T62"), TF_SIL_IN, 1, 0, NULL, NULL), tcrow(ui, m, L("Lang.T76"), TF_SIL_HEAD, L("Lang.T77"), TF_SIL_TAIL),
		tcrow(ui, m, L("Lang.T78"), TF_SIL_NEW, NULL, 0), fr(ui, m, L("Lang.T18"), TF_SIL_OUT, 0, 1, "with_silence.dtshd", NULL), xtk_align(go(ui, L("Lang.T74"), ACT_ST_SIL), XENT_FLEX_ALIGN_START)));
	case 6: return card(ui, 10, xtk_kids(T(ui, L("Lang.T80"), 14, XTK_FONT_SEMI_BOLD), fr(ui, m, L("Lang.T6"), TF_RE_FILE, 1, 0, NULL, NULL),
		row(ui, 10, xtk_kids(sz(xtk_text(ui, L("Lang.T78"), (XtkTextDesc) {.size = 14}), 80, NAN), sz(tip(ui, tb(ui, m, NULL, TF_RE_START), m, "Tip.Timecode"), 150, NAN), xtk_text(ui, L("Lang.T84"), (XtkTextDesc) {.size = 14}),
			sz(combo(ui, kFpsStream, 6, SF_RE_FPS, m->sf[SF_RE_FPS]), 130, NAN))), xtk_align(go(ui, L("Lang.T79"), ACT_ST_RESTRIPE), XENT_FLEX_ALIGN_START)));
	case 7: return card(ui, 10, xtk_kids(T(ui, L("Lang.T86"), 14, XTK_FONT_SEMI_BOLD), fr(ui, m, L("Lang.T6"), TF_META_FILE, 1, 0, NULL, NULL),
		row(ui, 10, xtk_kids(sz(xtk_text(ui, L("Lang.T78"), (XtkTextDesc) {.size = 14}), 80, NAN), sz(tip(ui, tb(ui, m, NULL, TF_META_START), m, "Tip.Timecode"), 150, NAN), xtk_text(ui, L("Lang.T84"), (XtkTextDesc) {.size = 14}),
			sz(combo(ui, kFpsStream, 6, SF_META_FPS, m->sf[SF_META_FPS]), 130, NAN))),
		row(ui, 10, xtk_kids(sz(xtk_text(ui, L("Lang.T87"), (XtkTextDesc) {.size = 14}), 80, NAN), sz(tip(ui, tb(ui, m, NULL, TF_META_DIAL), m, "Tip.MetaDialNorm"), 150, NAN), dim(ui, "dBFS", 14, false))),
		xtk_align(go(ui, L("Lang.T88"), ACT_ST_META), XENT_FLEX_ALIGN_START)));
	case 8: {
		XtkEl **rows = xtk_children_alloc(ui, m->nrows_append + 1);
		for (int i = 0; i < m->nrows_append; i++)
			rows[i] = row(ui, 8, xtk_kids(gr(tb(ui, m, ".dtshd", TF_APP + i * 3), 1), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_ACT, ACT_ROW_BROWSE + i)}),
				sz(tb(ui, m, NULL, TF_APP + i * 3 + 1), 120, NAN), sz(tb(ui, m, NULL, TF_APP + i * 3 + 2), 120, NAN), xtk_button(ui, "✕", (XtkButtonDesc) {.click = xtk_msg_i(MSG_ACT, ACT_ROW_REMOVE + i)})));
		rows[m->nrows_append] = NULL;
		return card(ui, 10, xtk_kids(T(ui, L("Lang.T90"), 14, XTK_FONT_SEMI_BOLD), fr(ui, m, L("Lang.T18"), TF_APPEND_OUT, 0, 1, "appended.dtshd", NULL), dim(ui, L("Lang.T91"), 14, false), col(ui, 8, rows),
			row(ui, 10, xtk_kids(btn(ui, L("Lang.T92"), ACT_ST_ADDROW, XTK_BUTTON_STANDARD), go(ui, L("Lang.T89"), ACT_ST_APPEND)))));
	}
	case 9: {
		int nb = m->npbr > 120 ? 120 : m->npbr;
		double mx = 1;
		for (int i = 0; i < m->npbr; i++) if (m->pbr[i] > mx) mx = m->pbr[i];
		XtkEl **bars = xtk_children_alloc(ui, nb + 1);
		for (int i = 0; i < nb; i++) {
			int a = i * m->npbr / nb, b = (i + 1) * m->npbr / nb;
			double v = 0;
			for (int k = a; k < (b > a ? b : a + 1) && k < m->npbr; k++) if (m->pbr[k] > v) v = m->pbr[k];
			XtkEl *bar = xtk_style(ui, sz(xtk_spacer(ui), 5, (float) (v / mx * 140) + 1), &(XtkStyle) {.mask = XTK_STYLE_BACKGROUND, .background = TC()->accent_default});
			bars[i] = bar;
		}
		bars[nb] = NULL;
		XtkEl *chart = m->npbr > 0 ? sz(xtk_row(ui, (XtkStackDesc) {.gap = 1, .align = XENT_FLEX_ALIGN_END, .padding = {8, 8, 8, 8}}, bars), NAN, 180) : NULL; /* DTS-HD: no blank chart area without data */
		return card(ui, 10, xtk_kids(T(ui, L("Lang.T94"), 14, XTK_FONT_SEMI_BOLD), row(ui, 10, xtk_kids(gr(tb(ui, m, L("Lang.T95"), TF_PBR_FILE), 1), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_BROWSE, TF_PBR_FILE)}), go(ui, L("Lang.T96"), ACT_ST_PBR))),
			chart, dim(ui, L("Lang.T97"), 14, false)));
	}
	default: return card(ui, 10, xtk_kids(T(ui, L("Lang.T99"), 14, XTK_FONT_SEMI_BOLD), row(ui, 10, xtk_kids(gr(tb(ui, m, "T I \"D:\\out\\title.dtshd\"", TF_RAWCMD), 1))),
		row(ui, 10, xtk_kids(btn(ui, L("Lang.T100"), ACT_ST_RAW, XTK_BUTTON_STANDARD), btn(ui, L("Lang.T101"), ACT_ST_CANCEL, XTK_BUTTON_STANDARD)))));
	}
}

/* StreamTools 各操作卡片的高度估算（逻辑像素）。fluxent/xent 在 scroll 内
   不做“剩余高度填充”，这里按窗口高度显式计算日志框高度，保证日志吸底。 */
static float st_body_h(const Model *m) {
	switch (m->st_tab) {
	case 0: case 1: return 112.0f;           /* 信息 / 校验：单行 */
	case 2: case 5: return 280.0f;           /* 拆分 / 加静音：四输入行+按钮 */
	case 3: case 4: case 7: return 239.0f;   /* 合并 / 裁剪 / 元数据 */
	case 6: return 196.0f;                   /* 重打时间码 */
	case 8: return 178.0f + m->nrows_append * 32.0f;
	case 9: return m->npbr > 0 ? 332.0f : 132.0f;   /* PBR：输入行+180 高曲线+说明（无数据时无图表） */
	default: return 152.0f;                  /* 原始命令 */
	}
}
static float st_log_h(const Model *m) {
	float wh = m->win_h > 200 ? (float) m->win_h : 800.0f;
	float h = wh - st_body_h(m) - 285.0f;
	if (m->op_visible) h -= 12.0f;
	if (h < 120.0f) h = 120.0f;
	return h;
}

static XtkEl *page_stream(XtkUi *ui, const Model *m) {
	static XtkSelectorItem items[11];
	static const char *keys[11] = {"Lang.T54", "Lang.T58", "Lang.T60", "Lang.T66", "Lang.T70", "Lang.T74", "Lang.T79", "Lang.T85", "Lang.T89", "Lang.T93", "Lang.T98"};
	for (int i = 0; i < 11; i++) items[i] = (XtkSelectorItem) {.text = L(keys[i])};
	XtkEl *sel = xtk_selector(ui, (XtkSelectorBarDesc) {.items = items, .nitem = 11, .sel = m->st_tab, .select = xtk_msg(MSG_ST_TAB)});
	int ts = m->tools_state;
	XtkEl *st = status_row(ui, ts, ts == 0 ? L("Lang.St.EngNotReady") : ts == 2 ? L("Lang.St.EngConnected") : L("Lang.St.EngIdle"));
	XtkEl *logc = card(ui, 6, xtk_kids(row(ui, 8, xtk_kids(sz(T(ui, L("Lang.T102"), 14, XTK_FONT_SEMI_BOLD), 200, NAN), dim(ui, m->op_status, 14, false))),
		m->op_visible ? sz(xtk_progress(ui, (XtkProgressDesc) {.indeterminate = m->op_indet}), NAN, 6) : NULL,
		sz(xtk_textbox(ui, NULL, (XtkTextBoxDesc) {.content = sb_str((Sb *) &m->st_log), .multiline = true, .readonly = true}), NAN, st_log_h(m))));
	XtkEl *c = xtk_column(ui, (XtkStackDesc) {.padding = {32, 12, 32, 32}, .gap = 12, .align = ST, .fill = false}, xtk_kids(page_title(ui, L("Lang.Stream.Title"), L("Lang.Stream.Subtitle"), st), sel, st_tab_body(ui, m), logc));
	return xtk_scroll(ui, (XtkScrollDesc) {0}, xtk_kids(c));
}

/* ---------- 设置页 ---------- */
static const char *TR(const Model *m, const char *zh, const char *en) { return m->sf[SF_LANG] == 1 ? en : zh; }
static XtkEl *setrow(XtkUi *ui, const Model *m, const char *title, const char *desc, XtkEl *ctl) {
	(void) m;
	return rowtop(ui, 12, xtk_kids(sz(col(ui, 1, xtk_kids(
			xtk_text(ui, title, (XtkTextDesc) {.size = 14, .nowrap = true}), desc ? xtk_text(ui, desc, (XtkTextDesc) {.size = 12, .color = TC()->text_secondary}) : NULL)), 300, NAN),
		gr(xtk_text(ui, "", (XtkTextDesc) {.size = 12, .nowrap = true}), 1.0f), ctl));
}
static XtkEl *setsec(XtkUi *ui, const char *t) {
	return xtk_margin(xtk_text(ui, t, (XtkTextDesc) {.size = 13, .weight = XTK_FONT_SEMI_BOLD, .color = TC()->text_secondary}), (XentInsets) {4, 6, 0, 0});
}

static XtkEl *scard(XtkUi *ui, const char *glyph, const char *title, const char *desc, XtkEl *ctl, XtkEl *below) {
	XtkEl *head = row(ui, 14, xtk_kids(
		sz(xtk_text(ui, glyph, (XtkTextDesc) {.font_family = "Segoe Fluent Icons", .size = 18, .nowrap = true}), 26, NAN),
		sz(col(ui, 2, xtk_kids(xtk_text(ui, title, (XtkTextDesc) {.size = 14, .nowrap = true}),
			desc ? xtk_text(ui, desc, (XtkTextDesc) {.size = 12, .color = TC()->text_secondary}) : NULL)), 360, NAN),
		gr(xtk_text(ui, "", (XtkTextDesc) {.size = 12, .nowrap = true}), 1.0f), ctl ? ctl : xtk_text(ui, "", (XtkTextDesc) {.size = 12, .nowrap = true})));
	return xtk_card(ui, (XtkStackDesc) {.padding = {16, 14, 16, 14}, .gap = 12, .align = ST, .fill = true}, below ? xtk_kids(head, below) : xtk_kids(head));
}
static XtkEl *sgroup(XtkUi *ui, XtkEl *kids[]) { return xtk_column(ui, (XtkStackDesc) {.gap = 2, .align = ST, .fill = true}, kids); }
static XtkEl *sw(XtkUi *ui, const Model *m, int f, const char *tipk) {
	return tip(ui, xtk_switch(ui, (XtkToggleDesc) {.checked = m->bf[f], .change = xtk_msg_i(MSG_BOOL, f)}), m, tipk);
}

static XtkEl *page_settings(XtkUi *ui, const Model *m) {
	static const char *names[5] = {"DtsJobQueue.exe", "DTSToolFramewrk.exe", "MAS-SAS_Authorizer.exe", "DTSHDVerify.exe", "AAFCOAPI.dll"};
	XtkEl **tools = xtk_children_alloc(ui, 6);
	int nok = 0;
	for (int i = 0; i < 5; i++) {
		nok += m->file_ok[i];
		tools[i] = row(ui, 8, xtk_kids(xtk_text(ui, m->file_ok[i] ? "\xE2\x9C\x93" : "\xE2\x9C\x97", (XtkTextDesc) {.size = 12, .color = xtk_color_hex(m->file_ok[i] ? 0x2E8B57 : 0xFF4500)}),
			xtk_text(ui, names[i], (XtkTextDesc) {.size = 12, .color = TC()->text_secondary, .nowrap = true})));
	}
	tools[5] = NULL;
	static char const *kLangs[2] = {"简体中文", "English"};
	char const **themes = (char const **) xtk_children_alloc(ui, 4);
	themes[0] = xtk_strdup(ui, L("Lang.Theme.System")); themes[1] = xtk_strdup(ui, L("Lang.Theme.Light")); themes[2] = xtk_strdup(ui, L("Lang.Theme.Dark"));
	char *engdesc = xtk_fmt(ui, m->tool_ok ? TR(m, "%d/5 个组件可用 · Windows 原生工具集", "%d/5 components available · native Windows toolset")
		: TR(m, "%d/5 个组件可用 · 工具集不完整", "%d/5 components available · toolset incomplete"), nok);

	XtkEl *g1 = sgroup(ui, xtk_kids(
		scard(ui, "\xEE\x9D\xB4", TR(m, "界面语言", "Language"), TR(m, "选择应用显示语言", "Choose display language"), sz(tip(ui, combo(ui, kLangs, 2, SF_LANG, m->sf[SF_LANG]), m, "Tip.Language"), 160, NAN), NULL),
		scard(ui, "\xEE\x9E\x90", TR(m, "显示主题", "Theme"), TR(m, "跟随系统，或固定浅色 / 深色", "Follow system, or force light / dark"), sz(tip(ui, combo(ui, themes, 3, SF_THEME, m->sf[SF_THEME]), m, "Tip.Theme"), 160, NAN), NULL)));
	XtkEl *g2 = sgroup(ui, xtk_kids(
		scard(ui, "\xEE\x9F\xB4", TR(m, "云母效果", "Mica effect"), TR(m, "窗口半透明桌面质感", "Translucent window backdrop"), sw(ui, m, BF_MICA, "Tip.Mica"), NULL)));
	XtkEl *g3 = sgroup(ui, xtk_kids(
		scard(ui, "\xEE\xA7\xB5", TR(m, "DTS-HD 编码引擎", "DTS-HD encoding engine"), engdesc,
			tip(ui, btn(ui, L("Lang.Settings.SaveReconnect"), ACT_SAVE_RECONNECT, XTK_BUTTON_ACCENT), m, "Tip.SaveReconnect"),
			/* merged module: toolset directory input below the engine row, stretched full width */
			col(ui, 6, xtk_kids(
				xtk_text(ui, TR(m, "工具集目录", "Toolset directory"), (XtkTextDesc) {.size = 14, .nowrap = true}),
				row(ui, 8, xtk_kids(gr(tip(ui, tb(ui, m, NULL, TF_TOOLDIR), m, "Tip.ToolDir"), 1), tip(ui, btn(ui, L("Lang.Common.Browse"), ACT_BROWSE_TOOLDIR, XTK_BUTTON_STANDARD), m, "Tip.BrowseFolder"))))))));
	XtkEl *g4 = sgroup(ui, xtk_kids(
		scard(ui, "\xEE\x9C\xAC", TR(m, "检查更新", "Check for updates"), m->update_status[0] ? m->update_status : TR(m, "手动检查是否有新版本", "Check manually for a new version"),
			row(ui, 8, xtk_kids(m->update_avail ? btn(ui, L("Lang.Settings.OpenDownload"), ACT_DOWNLOAD, XTK_BUTTON_SUBTLE) : NULL,
				tip(ui, btn(ui, L("Lang.Settings.CheckUpdate"), ACT_CHECKUPD, XTK_BUTTON_STANDARD), m, "Tip.CheckUpdate"))), NULL)));
	XtkEl *g5 = sgroup(ui, xtk_kids(
		scard(ui, "\xEE\xA5\x86", "DTS-HD Master Audio Suite Encoder", "v" APP_VERSION " \xC2\xB7 C / Fluxent \xC2\xB7 DtsJobQueue", NULL, NULL),
		scard(ui, "\xEE\x9D\xBB", TR(m, "作者", "Authors"), "cgyihai / linmeng", NULL, NULL),
		scard(ui, "\xEE\xA0\x8F", L("Lang.Settings.Homepage"), "github.com/" APP_REPO_OWNER "/" APP_REPO_NAME,
			xtk_link(ui, TR(m, "打开主页", "Open"), (XtkHyperlinkDesc) {.url = "https://github.com/" APP_REPO_OWNER "/" APP_REPO_NAME}), NULL)));

	XtkEl *c = xtk_column(ui, (XtkStackDesc) {.padding = {32, 12, 32, 24}, .gap = 6, .align = ST, .fill = true}, xtk_kids(page_title(ui, L("Lang.Settings.Title"), NULL, NULL),
		setsec(ui, TR(m, "常规", "General")), g1, setsec(ui, TR(m, "外观与行为", "Appearance & behavior")), g2,
		setsec(ui, TR(m, "组件", "Components")), g3, setsec(ui, TR(m, "更新", "Updates")), g4,
		setsec(ui, TR(m, "关于", "About")), g5, dialogs(ui, m)));
	return xtk_scroll(ui, (XtkScrollDesc) {0}, xtk_kids(c));
}

/* ---------- 主视图 ---------- */

static XtkEl *dlg_text_card(XtkUi *ui, const char *txt) {
	XtkEl *t = xtk_text(ui, txt && txt[0] ? txt : " ", (XtkTextDesc) {.size = 14, .font_family = "Consolas"});
	return gr(xtk_card(ui, (XtkStackDesc) {.padding = {16, 14, 16, 14}, .align = ST, .fill = true},
		xtk_kids(gr(xtk_scroll(ui, (XtkScrollDesc) {0}, xtk_kids(t)), 1))), 1);
}
XtkEl *dlgwin_view(XtkUi *ui, void *model) {
	DlgWin *d = (DlgWin *) model;
	const Model *m = d->m;
	XtkEl *body, *foot;
	char *foot_note = NULL;
	if (d->kind == DK_QUEUE) {
		int n = 0;
		XtkEl *list = queue_list(ui, m, &n);
		body = gr(xtk_card(ui, (XtkStackDesc) {.padding = {16, 12, 16, 12}, .align = ST, .fill = true}, xtk_kids(list)), 1);
		foot_note = xtk_fmt(ui, TR(m, "共 %d 项任务", "%d task(s)"), n);
		foot = row(ui, 6, xtk_kids(tip(ui, btn(ui, "↑", ACT_Q_UP, XTK_BUTTON_STANDARD), m, "Tip.QueueUp"), tip(ui, btn(ui, "↓", ACT_Q_DOWN, XTK_BUTTON_STANDARD), m, "Tip.QueueDown"), gr(xtk_text(ui, "", (XtkTextDesc) {.size = 12}), 1),
			tip(ui, btn(ui, TR(m, "清除已完成", "Clear finished"), ACT_Q_CLEARDONE, XTK_BUTTON_STANDARD), m, "Tip.QueueClearDone"), tip(ui, btn(ui, TR(m, "清除", "Clear"), ACT_Q_CLEAR, XTK_BUTTON_STANDARD), m, "Tip.QueueClear"),
			tip(ui, colored_btn(ui, TR(m, "终止编码", "Stop"), ACT_ABORT, 0xE53935), m, "Tip.Stop")));
	} else {
		const char *txt = d->text;
		if (d->kind == DK_LOG) {
			const char *all = sb_str((Sb *) &m->log);
			int lines = 0;
			for (const char *p = all; *p; p++) if (*p == '\n') lines++;
			foot_note = xtk_fmt(ui, TR(m, "共 %d 行", "%d line(s)"), lines);
			txt = all;
		}
		body = dlg_text_card(ui, txt);
		foot = row(ui, 8, xtk_kids(gr(foot_note ? dim(ui, foot_note, 12, false) : xtk_text(ui, "", (XtkTextDesc) {.size = 12}), 1),
			btn(ui, TR(m, "复制全部", "Copy all"), ACT_DLG_COPY, XTK_BUTTON_STANDARD), btn(ui, TR(m, "关闭", "Close"), ACT_DLG_CLOSE, XTK_BUTTON_STANDARD)));
		foot_note = NULL;
	}
	if (d->kind == DK_QUEUE) {
		foot = col(ui, 8, xtk_kids(foot, dim(ui, foot_note, 12, false)));
	}
	XtkEl *root = xtk_column(ui, (XtkStackDesc) {.padding = {20, 10, 20, 16}, .gap = 10, .align = ST, .fill = true},
		xtk_kids(T(ui, d->heading, 22, XTK_FONT_SEMI_BOLD), dim(ui, d->sub, 12, true), body, foot));
	return xtk_keyed(ui, xtk_fmt(ui, "dlg-t%d", m->sf[SF_THEME]), xtk_grow(root, 1.0f));
}

XtkEl *app_view(XtkUi *ui, void *model) {
	Model *m = (Model *) model;
	static int perfon = -1;
	if (perfon < 0) perfon = getenv("DTS_PERF") ? 1 : 0;
	LARGE_INTEGER pfq, pf0;
	if (perfon) { QueryPerformanceFrequency(&pfq); QueryPerformanceCounter(&pf0); }
	extern const char *g_flux_nav_settings_label;
	extern const char *g_flux_nav_close_tip;
	extern const char *g_flux_nav_back_tip;
	g_flux_nav_settings_label = m->sf[SF_LANG] == 1 ? "Settings" : "设置";
	g_flux_nav_close_tip = m->sf[SF_LANG] == 1 ? "Close Navigation" : "关闭导航";
	g_flux_nav_back_tip = m->sf[SF_LANG] == 1 ? "Back" : "返回";
	init_static();
	static XtkNavItemDesc items[2];
	items[0] = (XtkNavItemDesc) {XTK_NAV_ITEM, "vec:music", L("Lang.Nav.Encode")};
	items[1] = (XtkNavItemDesc) {XTK_NAV_ITEM, "vec:eq", L("Lang.Nav.Stream")};
	XtkEl *page = m->page == XTK_NAV_SETTINGS ? page_settings(ui, m) : m->page == 1 ? page_stream(ui, m) : page_encode(ui, m);
	XtkNavTransitionKind tr = xtk_nav_recommended_transition(m->prev_page, m->page, XTK_NAV_PANE_LEFT);
	XtkEl *frame = xtk_keyed(ui, "page-frame", xtk_grow(xtk_frame(ui, (XtkFrameDesc) {.transition = tr, .page_key = m->page + 1},
		xtk_grow(xtk_keyed(ui, xtk_fmt(ui, "page-%d", m->page), page), 1.0f)), 1.0f));
	XtkEl *nav = xtk_nav(ui, (XtkNavDesc) {.items = items, .nitem = 2, .sel = m->page, .window_title_bar = XTK_NAV_TITLE_BAR_COMPACT, .back_button = XTK_NAV_BACK_COLLAPSED, .pane_mode = XTK_NAV_PANE_LEFT,
		.app_title = "DTS-HD Master Audio Suite", .select = xtk_msg(MSG_NAV)}, xtk_kids(frame));
	XtkEl *root = xtk_keyed(ui, xtk_fmt(ui, "root-t%d", m->sf[SF_THEME]), xtk_grow(nav, 1.0f));
	if (perfon) {
		LARGE_INTEGER pf1; QueryPerformanceCounter(&pf1);
		double ms = (pf1.QuadPart - pf0.QuadPart) * 1000.0 / pfq.QuadPart;
		FILE *f = fopen(getenv("DTS_PERF"), "a");
		if (f) { fprintf(f, "view build page=%d: %.1fms @%lums\n", m->page, ms, GetTickCount()); fclose(f); }
	}
	return root;
}
