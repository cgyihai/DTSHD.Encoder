p = 'src/ui.c'
s = open(p, encoding='utf-8').read()

old = s[s.index('static XtkEl *page_title('):s.index('/* ---------- 编码页 ---------- */')]
new = '''static XtkEl *page_title(XtkUi *ui, const char *title, const char *sub, XtkEl *status) {
	(void) sub;
	return sz(col(ui, 2, xtk_kids(T(ui, title, 28, XTK_FONT_SEMI_BOLD), status ? xtk_margin(status, (XentInsets) {0, 4, 0, 0}) : xtk_text(ui, " ", (XtkTextDesc) {.size = 12, .nowrap = true}))), NAN, 68);
}

'''
s = s.replace(old, new)

s = s.replace('.padding = {32, 32, 32, 24}', '.padding = {32, 40, 32, 24}').replace('.padding = {32, 8, 32, 16}', '.padding = {32, 40, 32, 16}')

old = '''	XtkEl *mode = row(ui, 8, xtk_kids(
		tip(ui, xtk_radio(ui, L("Lang.T1"), (XtkToggleDesc) {.checked = m->bf[BF_SINGLE], .change = xtk_msg_i(MSG_RADIO_MODE, 1)}), m, "Tip.SingleMode"),
		tip(ui, xtk_radio(ui, L("Lang.T2"), (XtkToggleDesc) {.checked = !m->bf[BF_SINGLE], .change = xtk_msg_i(MSG_RADIO_MODE, 0)}), m, "Tip.SplitMode"),
		tip(ui, chk(ui, m, L("Lang.Encode.AutoDetectLayout"), BF_AUTODETECT), m, "Tip.AutoDetectLayout")));'''
new = '''	XtkEl *mode = wrap(ui, 8, xtk_kids(
		sz(tip(ui, xtk_radio(ui, L("Lang.T1"), (XtkToggleDesc) {.checked = m->bf[BF_SINGLE], .change = xtk_msg_i(MSG_RADIO_MODE, 1)}), m, "Tip.SingleMode"), 120, NAN),
		sz(tip(ui, xtk_radio(ui, L("Lang.T2"), (XtkToggleDesc) {.checked = !m->bf[BF_SINGLE], .change = xtk_msg_i(MSG_RADIO_MODE, 0)}), m, "Tip.SplitMode"), 190, NAN),
		sz(tip(ui, chk(ui, m, L("Lang.Encode.AutoDetectLayout"), BF_AUTODETECT), m, "Tip.AutoDetectLayout"), 170, NAN)));'''
assert old in s
s = s.replace(old, new)

old = s[s.index('	XtkEl *h51 = wrap(ui, 16'):s.index('	XtkEl *f51 =')]
new = '''	XtkEl *h51 = wrap(ui, 12, xtk_kids(sz(T(ui, L("Lang.T47"), 14, XTK_FONT_SEMI_BOLD), 150, NAN), sz(tip(ui, chk(ui, m, L("Lang.T48"), BF_USE51), m, "Tip.Downmix51"), 90, NAN),
		sz(tip(ui, chk(ui, m, L("Lang.T49"), BF_USECUR), m, "Tip.KeepCurrent"), 180, NAN), sz(tip(ui, chk(ui, m, L("Lang.T50"), BF_LEGACY), m, "Tip.LegacyMatrix"), 180, NAN)));
'''
s = s.replace(old, new)
old = s[s.index('	XtkEl *h20 = wrap(ui, 16'):s.index('	XtkEl *f20 =')]
new = '''	XtkEl *h20 = wrap(ui, 12, xtk_kids(sz(T(ui, L("Lang.T51"), 14, XTK_FONT_SEMI_BOLD), 150, NAN), sz(tip(ui, chk(ui, m, L("Lang.T48"), BF_USE20), m, "Tip.Downmix20"), 90, NAN),
		sz(tip(ui, xtk_radio(ui, "Lo/Ro", (XtkToggleDesc) {.checked = !m->bf[BF_LTRT], .change = xtk_msg_i(MSG_BOOL, BF_LTRT | 0x4000)}), m, "Tip.LoRo"), 90, NAN),
		sz(tip(ui, xtk_radio(ui, "Lt/Rt", (XtkToggleDesc) {.checked = m->bf[BF_LTRT], .change = xtk_msg_i(MSG_BOOL, BF_LTRT)}), m, "Tip.LtRt"), 90, NAN),
		sz(tip(ui, chk(ui, m, L("Lang.T52"), BF_SATUR), m, "Tip.Saturation"), 180, NAN), sz(tip(ui, chk(ui, m, L("Lang.T53"), BF_EMBDMX), m, "Tip.EmbeddedDownmix"), 200, NAN)));
'''
s = s.replace(old, new)

a = s.index('static XtkEl *page_settings(')
b = s.index('/* ---------- 主视图 ---------- */')
page = open('tools/settings_page.c.txt', encoding='utf-8').read()
icons = {'GLANG': 0xE774, 'GTHEME': 0xE790, 'GMICA': 0xE7F4, 'GANIM': 0xE7B3, 'GTIP': 0xE897, 'GENG': 0xE9F5, 'GDIR': 0xE8B7,
         'GDET': 0xE721, 'GUPD': 0xE895, 'GSYNC': 0xE72C, 'GABOUT': 0xE946, 'GAUTH': 0xE77B, 'GHOME': 0xE80F}
for k, v in icons.items():
    page = page.replace('"%s"' % k, '"%s"' % ''.join('\\x%02X' % x for x in chr(v).encode('utf-8')))
s = s[:a] + page + s[b:]
open(p, 'w', encoding='utf-8').write(s)
print('ok')
