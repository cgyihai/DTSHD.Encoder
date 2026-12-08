import io, re

p = 'src/app.c'
s = io.open(p, encoding='utf-8', newline='').read()

s = s.replace('''static void query_meta(Model *m, int target, const char *file) {
	if (target == 1) { strcpy(m->tf[TF_RE_START] ? (char *) "" : "", ""); }
	if (!file[0]''', '''static void query_meta(Model *m, int target, const char *file) {
	if (!file[0]''')

s = s.replace('''static bool req(Model *m, int a, int b2, int c) {
	int f[3] = {a, b2, c};
	for (int i = 0; i < 3; i++) if (f[i] >= 0 && !trimmed_dup(tf_get(m, f[i]))[0]) { st_log(m, "请填写所有必填的文件/输出字段。"); return false; }
	return true;
}''', '''static bool req(Model *m, int a, int b2, int c) {
	int f[3] = {a, b2, c};
	for (int i = 0; i < 3; i++) if (f[i] >= 0 && fld_empty(m, f[i])) { st_log(m, "请填写所有必填的文件/输出字段。"); return false; }
	return true;
}''')

s = s.replace('''		char *last = NULL;
		for (char *tok = strtok_s(line, ",\\t;", &(char *){NULL}); 0;) (void) tok;
		char *p = line + strlen(line);''', '''		char *p = line + strlen(line);''')
s = s.replace('''		while (p > line && !strchr(",\\t; ", p[-1])) p--;
		last = p;
		if (p == line) continue;
		char *e = NULL;
		double v = strtod(last, &e);
		if (e == last) continue;''', '''		while (p > line && !strchr(",\\t; ", p[-1])) p--;
		if (p == line) continue;
		char *e = NULL;
		double v = strtod(p, &e);
		if (e == p) continue;''')

s = s.replace('HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", L"/repos/" L"" L"cgyihai/DTSHD.Encoder.Avalonia/releases/latest", NULL, NULL, NULL, WINHTTP_FLAG_SECURE) : NULL;',
              'HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", L"/repos/cgyihai/DTSHD.Encoder.Avalonia/releases/latest", NULL, NULL, NULL, WINHTTP_FLAG_SECURE) : NULL;')

s = s.replace('	case MSG_RADIO_MODE: m->bf[BF_SINGLE] = msg.i != 0; break;',
              '	case MSG_RADIO_MODE: if (msg.b) m->bf[BF_SINGLE] = msg.i != 0; break;')
s = s.replace('	case MSG_JOB_SEL: m->sel_job = msg.i; break;',
              '	case MSG_JOB_SEL: if (msg.b) m->sel_job = msg.i; break;')

s = s.replace('''	case MSG_BOOL: {
		int f = msg.i;
		if (f < 0 || f >= BF_COUNT) break;
		m->bf[f] = msg.b;''', '''	case MSG_BOOL: {
		int f = msg.i;
		if (f & 0x4000) {
			/* 单选反相编码：仅“选中”事件生效，置 false */
			f &= ~0x4000;
			if (f < BF_COUNT && msg.b) m->bf[f] = false;
			break;
		}
		if (f < 0 || f >= BF_COUNT) break;
		m->bf[f] = msg.b;''')

s = s.replace('		for (int i = 0; i < nl; i++) if (!trimmed_dup(tf_get(m, TF_CH0 + i))[0]) { verr = "请填入所有声道的输入文件。"; break; }',
              '		for (int i = 0; i < nl; i++) if (fld_empty(m, TF_CH0 + i)) { verr = "请填入所有声道的输入文件。"; break; }')

s = s.replace('''/* ========================================================= 时间码 ========================================================= */''', '''static bool fld_empty(const Model *m, int f) {
	for (const char *p = tf_get(m, f); *p; p++) if (*p != ' ' && *p != '\\t') return false;
	return true;
}

/* ========================================================= 时间码 ========================================================= */''')

s = s.replace('''		char *u = ansi2u(sb_str(&out), out.n);
		post_str(MSG_TOOL_FRAME + 0, ""); /* 触发刷新占位 */
		char *line = u;
		post_str_i(MSG_LOG, 1, 0, false, line); /* i=1 → 写入 StreamTools 日志 */
		free(u); sb_free(&out);''', '''		char *u = ansi2u(sb_str(&out), out.n);
		post_str_i(MSG_LOG, 1, 0, false, u); /* i=1 → 写入 StreamTools 日志 */
		free(u); sb_free(&out);''')

io.open(p, 'w', encoding='utf-8', newline='').write(s)
print("app.c patched")

p = 'src/ui.c'
s = io.open(p, encoding='utf-8', newline='').read()

s = s.replace('''	XtkEl *hdr = row(ui, 6, xtk_kids(gr(page_title(ui, L("Lang.Encode.Title"), L("Lang.Encode.Subtitle"), status_row(ui, m->eng_state, m->eng_text)), 1.0f),
		tip(ui, btn(ui, L("Lang.Encode.ResetDefaults"), ACT_RESET, XTK_BUTTON_STANDARD), m, "Tip.ResetDefaults"), tip(ui, btn(ui, L("Lang.Encode.LoadSettings"), ACT_LOAD, XTK_BUTTON_STANDARD), m, "Tip.LoadSettings"),
		tip(ui, btn(ui, L("Lang.Encode.SaveSettings"), ACT_SAVE, XTK_BUTTON_STANDARD), m, "Tip.SaveSettings"), tip(ui, btn(ui, L("Lang.Encode.SaveSettingsAs"), ACT_SAVEAS, XTK_BUTTON_STANDARD), m, "Tip.SaveSettingsAs")));
	XtkEl *hdr2 = xtk_row''', '''	XtkEl *hdr2 = xtk_row''')
s = s.replace('''		tip(ui, btn(ui, L("Lang.Encode.SaveSettingsAs"), ACT_SAVEAS, XTK_BUTTON_STANDARD), m, "Tip.SaveSettingsAs")));
	(void) hdr;
''', '''		tip(ui, btn(ui, L("Lang.Encode.SaveSettingsAs"), ACT_SAVEAS, XTK_BUTTON_STANDARD), m, "Tip.SaveSettingsAs")));
''')

s = s.replace('''static XtkEl *labeled_small(XtkUi *ui, const char *name, float lw, int f) {
	return row(ui, 4, xtk_kids(sz(xtk_text(ui, name, (XtkTextDesc) {.size = 14}), lw, NAN), sz(xtk_textbox(ui, NULL, (XtkTextBoxDesc) {.content = tf_get(G.m, f), .change = xtk_msg_i(MSG_TEXT, f)}), 62, NAN)));
}''', '''static XtkEl *labeled_small(XtkUi *ui, const Model *m, const char *name, float lw, int f) {
	return row(ui, 4, xtk_kids(sz(xtk_text(ui, name, (XtkTextDesc) {.size = 14}), lw, NAN), sz(tb(ui, m, NULL, f), 62, NAN)));
}''')
s = re.sub(r'labeled_small\(ui, "', 'labeled_small(ui, m, "', s)

s = s.replace('''static XtkEl *tgl(XtkUi *ui, const Model *m, const char *label, int bf) {
	return xtk_button(ui, label, (XtkButtonDesc) {.style = m->bf[bf] ? XTK_BUTTON_ACCENT : XTK_BUTTON_STANDARD, .click = xtk_msg_i(MSG_BOOL, bf)});
}
''', '')

s = s.replace('''		xtk_radio(ui, "Unison", (XtkToggleDesc) {.checked = !m->bf[BF_AAFINDEP], .change = xtk_msg_i(MSG_BOOL, BF_AAFINDEP)}),
		xtk_radio(ui, "Independent", (XtkToggleDesc) {.checked = m->bf[BF_AAFINDEP], .change = (XtkMsg) {.tag = MSG_BOOL, .i = BF_AAFINDEP}})));''', '''		xtk_radio(ui, "Unison", (XtkToggleDesc) {.checked = !m->bf[BF_AAFINDEP], .change = xtk_msg_i(MSG_BOOL, BF_AAFINDEP | 0x4000)}),
		xtk_radio(ui, "Independent", (XtkToggleDesc) {.checked = m->bf[BF_AAFINDEP], .change = xtk_msg_i(MSG_BOOL, BF_AAFINDEP)})));''')
s = s.replace('''		tip(ui, xtk_radio(ui, "Lo/Ro", (XtkToggleDesc) {.checked = !m->bf[BF_LTRT], .change = xtk_msg_i(MSG_BOOL, BF_LTRT)}), m, "Tip.LoRo"),''', '''		tip(ui, xtk_radio(ui, "Lo/Ro", (XtkToggleDesc) {.checked = !m->bf[BF_LTRT], .change = xtk_msg_i(MSG_BOOL, BF_LTRT | 0x4000)}), m, "Tip.LoRo"),''')

s = s.replace('row(ui, 10, xtk_kids(gr(tb(ui, m, L("Lang.T56"), TF_INFO_FILE), 1), btn(ui, L("Lang.Common.Browse"), 0, XTK_BUTTON_STANDARD), go(ui, L("Lang.T57"), ACT_ST_INFO)))',
              'row(ui, 10, xtk_kids(gr(tb(ui, m, L("Lang.T56"), TF_INFO_FILE), 1), xtk_button(ui, L("Lang.Common.Browse"), (XtkButtonDesc) {.click = xtk_msg_i(MSG_BROWSE, TF_INFO_FILE)}), go(ui, L("Lang.T57"), ACT_ST_INFO)))')

io.open(p, 'w', encoding='utf-8', newline='').write(s)
print("ui.c patched")
