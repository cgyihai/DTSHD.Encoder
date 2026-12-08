import io
p = 'src/ui.c'
s = io.open(p, encoding='utf-8').read()

# --- 2. speaker diagram: smaller fixed squares, centered title ---
old = '''				XtkEl *cc = xtk_column(ui, (XtkStackDesc) {.align = CEN, .justify = XENT_FLEX_JUSTIFY_CENTER}, xtk_kids(t));
				inner = xtk_style(ui, sz(cc, 30, 26), &(XtkStyle) {.mask = XTK_STYLE_BACKGROUND | XTK_STYLE_CORNER_RADIUS, .background = xtk_color_hex(lfe ? 0xC88612 : 0xF5A623), .corner_radius = 6});
			} else inner = sz(xtk_spacer(ui), 30, 26);
			cells[c] = sz(xtk_column(ui, (XtkStackDesc) {.align = CEN, .justify = XENT_FLEX_JUSTIFY_CENTER}, xtk_kids(inner)), 40, 30);'''
assert old in s, 'spk cells'
s = s.replace(old, '''				XtkEl *cc = xtk_column(ui, (XtkStackDesc) {.align = CEN, .justify = XENT_FLEX_JUSTIFY_CENTER}, xtk_kids(t));
				inner = xtk_style(ui, sz(cc, 22, 22), &(XtkStyle) {.mask = XTK_STYLE_BACKGROUND | XTK_STYLE_CORNER_RADIUS, .background = xtk_color_hex(lfe ? 0xC88612 : 0xF5A623), .corner_radius = 5});
			} else inner = sz(xtk_spacer(ui), 22, 22);
			cells[c] = sz(xtk_column(ui, (XtkStackDesc) {.align = CEN, .justify = XENT_FLEX_JUSTIFY_CENTER}, xtk_kids(inner)), 30, 25);''', 1)

old = '''	rows[4] = extras[0] ? sz(xtk_text(ui, xtk_strdup(ui, extras), (XtkTextDesc) {.size = 11, .color = xtk_color_hex(0xF5A623), .align = XTK_TEXT_CENTER}), 134, 14) : NULL;
	rows[5] = NULL;
	if (!rows[4]) rows[4] = NULL;
	FluxThemeColors const *c = TC();
	XtkEl *colm = xtk_column(ui, (XtkStackDesc) {.padding = {8, 8, 8, 8}, .gap = 2, .align = ST, .justify = XENT_FLEX_JUSTIFY_SPACE_BETWEEN}, rows);
	return xtk_style(ui, sz(colm, 150, 150), &(XtkStyle) {.mask = XTK_STYLE_BACKGROUND | XTK_STYLE_BORDER_COLOR | XTK_STYLE_BORDER_WIDTH | XTK_STYLE_CORNER_RADIUS,
	                                                       .background = c->card_bg_default, .border_color = c->card_stroke_default, .border_width = 1, .corner_radius = 12});'''
assert old in s, 'spk card'
s = s.replace(old, '''	rows[4] = extras[0] ? sz(xtk_text(ui, xtk_strdup(ui, extras), (XtkTextDesc) {.size = 11, .color = xtk_color_hex(0xF5A623), .align = XTK_TEXT_CENTER}), 104, 14) : NULL;
	rows[5] = NULL;
	if (!rows[4]) rows[4] = NULL;
	FluxThemeColors const *c = TC();
	XtkEl *colm = xtk_column(ui, (XtkStackDesc) {.padding = {7, 7, 7, 7}, .gap = 1, .align = ST, .justify = XENT_FLEX_JUSTIFY_SPACE_BETWEEN}, rows);
	return xtk_style(ui, sz(colm, 118, 122), &(XtkStyle) {.mask = XTK_STYLE_BACKGROUND | XTK_STYLE_BORDER_COLOR | XTK_STYLE_BORDER_WIDTH | XTK_STYLE_CORNER_RADIUS,
	                                                       .background = c->card_bg_default, .border_color = c->card_stroke_default, .border_width = 1, .corner_radius = 12});''', 1)

old = '.size = 11, .weight = XTK_FONT_SEMI_BOLD, .align = XTK_TEXT_CENTER, .color = xtk_color_hex(0x202020), .nowrap = true}'
assert old in s, 'spk text'
s = s.replace(old, '.size = 10, .weight = XTK_FONT_SEMI_BOLD, .align = XTK_TEXT_CENTER, .color = xtk_color_hex(0x202020), .nowrap = true}', 1)

old = '''	XtkEl *right = col(ui, 6, xtk_kids(sz(dim(ui, L("Lang.T5"), 12, false), 150, NAN), tip(ui, speaker_layout(ui, m), m, "Tip.SpeakerLayout")));'''
assert old in s, 'spk title'
s = s.replace(old, '''	XtkEl *right = col(ui, 6, xtk_kids(sz(xtk_text(ui, L("Lang.T5"), (XtkTextDesc) {.size = 12, .color = TC()->text_secondary, .align = XTK_TEXT_CENTER, .nowrap = true}), 118, NAN), tip(ui, speaker_layout(ui, m), m, "Tip.SpeakerLayout")));''', 1)

# --- 3. action bar: start/stop at right end ---
old = '''	XtkEl *acts = wrap(ui, 10, xtk_kids(tip(ui, colored_btn(ui, L("Lang.Encode.Start"), ACT_ENCODE, 0x0078D4), m, "Tip.Start"), tip(ui, colored_btn(ui, L("Lang.Encode.Stop"), ACT_ABORT, 0xE53935), m, "Tip.Stop"),
		tip(ui, btn(ui, L("Lang.Encode.OpenQueue"), ACT_QUEUE, XTK_BUTTON_STANDARD), m, "Tip.OpenQueue"),
		xtk_margin(tip(ui, btn(ui, L("Lang.Encode.PreviewCfg"), ACT_PREV_CFG, XTK_BUTTON_STANDARD), m, "Tip.PreviewCfg"), (XentInsets) {16, 0, 0, 0}),
		tip(ui, btn(ui, L("Lang.Encode.PreviewCmd"), ACT_PREV_CMD, XTK_BUTTON_STANDARD), m, "Tip.PreviewCmd"), tip(ui, btn(ui, L("Lang.Encode.ViewLog"), ACT_VIEWLOG, XTK_BUTTON_STANDARD), m, "Tip.ViewLog")));'''
assert old in s, 'action bar'
s = s.replace(old, '''	XtkEl *acts = row(ui, 10, xtk_kids(
		tip(ui, btn(ui, L("Lang.Encode.OpenQueue"), ACT_QUEUE, XTK_BUTTON_STANDARD), m, "Tip.OpenQueue"),
		tip(ui, btn(ui, L("Lang.Encode.PreviewCfg"), ACT_PREV_CFG, XTK_BUTTON_STANDARD), m, "Tip.PreviewCfg"),
		tip(ui, btn(ui, L("Lang.Encode.PreviewCmd"), ACT_PREV_CMD, XTK_BUTTON_STANDARD), m, "Tip.PreviewCmd"),
		tip(ui, btn(ui, L("Lang.Encode.ViewLog"), ACT_VIEWLOG, XTK_BUTTON_STANDARD), m, "Tip.ViewLog"),
		gr(xtk_text(ui, "", (XtkTextDesc) {.size = 12, .nowrap = true}), 1.0f),
		tip(ui, colored_btn(ui, L("Lang.Encode.Start"), ACT_ENCODE, 0x0078D4), m, "Tip.Start"), tip(ui, colored_btn(ui, L("Lang.Encode.Stop"), ACT_ABORT, 0xE53935), m, "Tip.Stop")));''', 1)

# --- 4. stream tools: input rows grow to fill width ---
old = '''	case 0: return card(ui, 10, xtk_kids(T(ui, L("Lang.T55"), 14, XTK_FONT_SEMI_BOLD), row(ui, 10, xtk_kids(sz(tb(ui, m, L("Lang.T56"), TF_INFO_FILE), 620, NAN), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_BROWSE, TF_INFO_FILE)}), go(ui, L("Lang.T57"), ACT_ST_INFO)))));'''
assert old in s, 'st tab0'
s = s.replace(old, '''	case 0: return card(ui, 10, xtk_kids(T(ui, L("Lang.T55"), 14, XTK_FONT_SEMI_BOLD), row(ui, 10, xtk_kids(gr(tb(ui, m, L("Lang.T56"), TF_INFO_FILE), 1), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_BROWSE, TF_INFO_FILE)}), go(ui, L("Lang.T57"), ACT_ST_INFO)))));''', 1)

old = '''	case 1: return card(ui, 10, xtk_kids(T(ui, L("Lang.T59"), 14, XTK_FONT_SEMI_BOLD), row(ui, 10, xtk_kids(sz(tb(ui, m, L("Lang.T56"), TF_VERIFY_FILE), 620, NAN), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_BROWSE, TF_VERIFY_FILE)}), go(ui, L("Lang.T58"), ACT_ST_VERIFY)))));'''
assert old in s, 'st tab1'
s = s.replace(old, '''	case 1: return card(ui, 10, xtk_kids(T(ui, L("Lang.T59"), 14, XTK_FONT_SEMI_BOLD), row(ui, 10, xtk_kids(gr(tb(ui, m, L("Lang.T56"), TF_VERIFY_FILE), 1), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_BROWSE, TF_VERIFY_FILE)}), go(ui, L("Lang.T58"), ACT_ST_VERIFY)))));''', 1)

old = '''		return card(ui, 10, xtk_kids(T(ui, L("Lang.T94"), 14, XTK_FONT_SEMI_BOLD), row(ui, 10, xtk_kids(sz(tb(ui, m, L("Lang.T95"), TF_PBR_FILE), 620, NAN), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_BROWSE, TF_PBR_FILE)}), go(ui, L("Lang.T96"), ACT_ST_PBR))),'''
assert old in s, 'st tab9'
s = s.replace(old, '''		return card(ui, 10, xtk_kids(T(ui, L("Lang.T94"), 14, XTK_FONT_SEMI_BOLD), row(ui, 10, xtk_kids(gr(tb(ui, m, L("Lang.T95"), TF_PBR_FILE), 1), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_BROWSE, TF_PBR_FILE)}), go(ui, L("Lang.T96"), ACT_ST_PBR))),''', 1)

old = '''			rows[i] = row(ui, 8, xtk_kids(sz(tb(ui, m, ".dtshd", TF_APP + i * 3), 620, NAN), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_ACT, ACT_ROW_BROWSE + i)}),'''
assert old in s, 'st append'
s = s.replace(old, '''			rows[i] = row(ui, 8, xtk_kids(gr(tb(ui, m, ".dtshd", TF_APP + i * 3), 1), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_ACT, ACT_ROW_BROWSE + i)}),''', 1)

old = '''	default: return card(ui, 10, xtk_kids(T(ui, L("Lang.T99"), 14, XTK_FONT_SEMI_BOLD), tb(ui, m, "T I \\"D:\\\\out\\\\title.dtshd\\"", TF_RAWCMD),'''
assert old in s, 'st raw'
s = s.replace(old, '''	default: return card(ui, 10, xtk_kids(T(ui, L("Lang.T99"), 14, XTK_FONT_SEMI_BOLD), row(ui, 10, xtk_kids(gr(tb(ui, m, "T I \\"D:\\\\out\\\\title.dtshd\\"", TF_RAWCMD), 1))),''', 1)

# --- 5. toolset dir textbox wider ---
old = 'sz(tip(ui, tb(ui, m, NULL, TF_TOOLDIR), m, "Tip.ToolDir"), 300, NAN)'
assert old in s, 'tooldir'
s = s.replace(old, 'sz(tip(ui, tb(ui, m, NULL, TF_TOOLDIR), m, "Tip.ToolDir"), 470, NAN)', 1)

io.open(p, 'w', encoding='utf-8').write(s)
print('ui.c patched')

# --- 1. startup maximized ---
import re
p2 = 'src/app.c'
s = io.open(p2, encoding='utf-8').read()
mch = re.search(r'void app_on_start\(FluxApp \*app\)\s*\{', s)
assert mch, 'on_start'
insert_pos = mch.end()
s = s[:insert_pos] + '\n\t/* start maximized so all content is visible (user request) */\n\tShowWindow(flux_app_hwnd(app), SW_MAXIMIZE);' + s[insert_pos:]
io.open(p2, 'w', encoding='utf-8').write(s)
print('app.c patched')
