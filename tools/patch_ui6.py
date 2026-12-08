import io

# --- 1. icon x: left margin == top margin exactly ---
p = 'ui-framework/fluxent-main/src/controls/data/flux_title_bar_data.h'
s = io.open(p, encoding='utf-8').read()
old = 'if (!back && !toggle) x = b->x + 1.0f;'
assert old in s, 'tb'
s = s.replace(old, 'if (!back && !toggle) x = b->x + (b->h - FLUX_TB_ICON) * 0.5f; /* DTS-HD: left margin == top margin */', 1)
io.open(p, 'w', encoding='utf-8').write(s)
print('titlebar patched')

# --- 2. speaker diagram: skip empty rows, compact square ---
p2 = 'src/ui.c'
s = io.open(p2, encoding='utf-8').read()

old = '''	XtkEl **rows = xtk_children_alloc(ui, 6);
	for (int r = 0; r < 4; r++) {
		XtkEl **cells = xtk_children_alloc(ui, 4);
		for (int c = 0; c < 3; c++) {
			XtkEl *inner = NULL;
			if (grid[r][c]) {'''
assert old in s, 'spk rows'
s = s.replace(old, '''	XtkEl **rows = xtk_children_alloc(ui, 6);
	int nr = 0;
	for (int r = 0; r < 4; r++) {
		if (!grid[r][0] && !grid[r][1] && !grid[r][2]) continue; /* DTS-HD: skip empty rows - no blank bands */
		XtkEl **cells = xtk_children_alloc(ui, 4);
		for (int c = 0; c < 3; c++) {
			XtkEl *inner = NULL;
			if (grid[r][c]) {''', 1)

old = '''		cells[3] = NULL;
		rows[r] = xtk_row(ui, (XtkStackDesc) {.justify = XENT_FLEX_JUSTIFY_SPACE_BETWEEN, .align = CEN}, cells);
	}
	rows[4] = extras[0] ? sz(xtk_text(ui, xtk_strdup(ui, extras), (XtkTextDesc) {.size = 11, .color = xtk_color_hex(0xF5A623), .align = XTK_TEXT_CENTER}), 104, 14) : NULL;
	rows[5] = NULL;
	if (!rows[4]) rows[4] = NULL;
	FluxThemeColors const *c = TC();
	XtkEl *colm = xtk_column(ui, (XtkStackDesc) {.padding = {7, 7, 7, 7}, .gap = 1, .align = ST, .justify = XENT_FLEX_JUSTIFY_SPACE_BETWEEN}, rows);
	return xtk_style(ui, sz(colm, 118, 122), &(XtkStyle) {.mask = XTK_STYLE_BACKGROUND | XTK_STYLE_BORDER_COLOR | XTK_STYLE_BORDER_WIDTH | XTK_STYLE_CORNER_RADIUS,
	                                                       .background = c->card_bg_default, .border_color = c->card_stroke_default, .border_width = 1, .corner_radius = 12});'''
assert old in s, 'spk card'
s = s.replace(old, '''		cells[3] = NULL;
		rows[nr++] = xtk_row(ui, (XtkStackDesc) {.justify = XENT_FLEX_JUSTIFY_SPACE_BETWEEN, .align = CEN}, cells);
	}
	rows[nr] = extras[0] ? sz(xtk_text(ui, xtk_strdup(ui, extras), (XtkTextDesc) {.size = 11, .color = xtk_color_hex(0xF5A623), .align = XTK_TEXT_CENTER}), 104, 14) : NULL;
	rows[nr + 1] = NULL;
	FluxThemeColors const *c = TC();
	XtkEl *colm = xtk_column(ui, (XtkStackDesc) {.padding = {7, 7, 7, 7}, .gap = 2, .align = ST, .justify = XENT_FLEX_JUSTIFY_SPACE_BETWEEN}, rows);
	float dh = 14.0f + nr * 25.0f + (nr - 1) * 2.0f + (extras[0] ? 16.0f : 0.0f); /* DTS-HD: compact height fits visible rows */
	return xtk_style(ui, sz(colm, 104, dh), &(XtkStyle) {.mask = XTK_STYLE_BACKGROUND | XTK_STYLE_BORDER_COLOR | XTK_STYLE_BORDER_WIDTH | XTK_STYLE_CORNER_RADIUS,
	                                                       .background = c->card_bg_default, .border_color = c->card_stroke_default, .border_width = 1, .corner_radius = 12});''', 1)

# --- 3. PBR: hide chart when no data ---
old = '''		XtkEl *chart = sz(xtk_row(ui, (XtkStackDesc) {.gap = 1, .align = XENT_FLEX_ALIGN_END, .padding = {8, 8, 8, 8}}, bars), NAN, 180);
		return card(ui, 10, xtk_kids(T(ui, L("Lang.T94"), 14, XTK_FONT_SEMI_BOLD), row(ui, 10, xtk_kids(gr(tb(ui, m, L("Lang.T95"), TF_PBR_FILE), 1), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_BROWSE, TF_PBR_FILE)}), go(ui, L("Lang.T96"), ACT_ST_PBR))),
			chart, dim(ui, L("Lang.T97"), 14, false)));'''
assert old in s, 'pbr'
s = s.replace(old, '''		XtkEl *chart = m->npbr > 0 ? sz(xtk_row(ui, (XtkStackDesc) {.gap = 1, .align = XENT_FLEX_ALIGN_END, .padding = {8, 8, 8, 8}}, bars), NAN, 180) : NULL; /* DTS-HD: no blank chart area without data */
		return card(ui, 10, xtk_kids(T(ui, L("Lang.T94"), 14, XTK_FONT_SEMI_BOLD), row(ui, 10, xtk_kids(gr(tb(ui, m, L("Lang.T95"), TF_PBR_FILE), 1), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_BROWSE, TF_PBR_FILE)}), go(ui, L("Lang.T96"), ACT_ST_PBR))),
			chart, dim(ui, L("Lang.T97"), 14, false)));''', 1)

# also fix st_body_h for PBR since chart may be absent (user's own height estimation)
old = '	case 9: return 332.0f;                   /* PBR：输入行+180 高曲线+说明 */'
if old in s:
    s = s.replace(old, '	case 9: return m->npbr > 0 ? 332.0f : 132.0f;   /* PBR：输入行+180 高曲线+说明（无数据时无图表） */', 1)

io.open(p2, 'w', encoding='utf-8').write(s)
print('ui.c patched')
