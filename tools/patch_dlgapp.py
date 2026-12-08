p = 'src/app.c'
s = open(p, encoding='utf-8').read()

# 1. dialog window machinery before apply_theme
code = r'''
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
	UINT dpi = GetDpiForWindow(d->hwnd);
	if (!dpi) dpi = 96;
	int w = (int) (880.0f * dpi / 96.0f), h = (int) (620.0f * dpi / 96.0f);
	RECT r;
	GetWindowRect(mh, &r);
	SetWindowPos(d->hwnd, NULL, r.left + ((r.right - r.left) - w) / 2, r.top + ((r.bottom - r.top) - h) / 2, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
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

static void apply_theme(Model *m) {'''
old = '\nstatic void apply_theme(Model *m) {'
assert old in s
s = s.replace(old, code, 1)

# theme change also updates dialogs
old = '''	flux_window_setdark(flux_app_window(G.app), dark);
	flux_app_redraw(G.app);
}'''
assert old in s
s = s.replace(old, '''	flux_window_setdark(flux_app_window(G.app), dark);
	flux_app_redraw(G.app);
	dlg_apply_theme_all(m);
}''', 1)

# 2. actions
old = 'case ACT_QUEUE: m->dialog = DLG_QUEUE; snprintf(m->dlg_title, sizeof m->dlg_title, "%s", "编码队列"); break;'
assert old in s
s = s.replace(old, 'case ACT_QUEUE: dlg_open(m, DK_QUEUE, LT(m, "编码队列", "Encode Queue"), LT(m, "编码队列", "Encode Queue"), LT(m, "关闭本窗口不会终止编码。编码由后台引擎驱动，可随时打开查看进度。", "Closing this window does not stop encoding. The background engine keeps running; reopen to check progress."), NULL); break;', 1)

old = '''		sset(&m->dlg_text, t);
		free(t);
		m->dialog = DLG_PREVIEW; m->dlg_editable = false;
		snprintf(m->dlg_title, sizeof m->dlg_title, "%s", L("Lang.Encode.PreviewCfg"));
		break;'''
assert old in s
s = s.replace(old, '''		dlg_open(m, DK_CFG, LT(m, "预览", "Preview"), L("Lang.Encode.PreviewCfg"), LT(m, "CfgWriter 生成的 .cfg 内容", "Contents of the .cfg generated by CfgWriter"), t);
		free(t);
		break;''', 1)

old = '''		sset(&m->dlg_text, c);
		free(c); free(s);
		m->dialog = DLG_PREVIEW; m->dlg_editable = true;
		snprintf(m->dlg_title, sizeof m->dlg_title, "%s", L("Lang.Encode.PreviewCmd"));
		break;'''
assert old in s
s = s.replace(old, '''		dlg_open(m, DK_CMD, LT(m, "预览", "Preview"), L("Lang.Encode.PreviewCmd"), LT(m, "DtsJobQueue.exe 命令行参数", "DtsJobQueue.exe command-line arguments"), c);
		free(c); free(s);
		break;''', 1)

old = 'case ACT_VIEWLOG: sset(&m->dlg_text, sb_str(&m->log)); m->dialog = DLG_PREVIEW; m->dlg_editable = false; snprintf(m->dlg_title, sizeof m->dlg_title, "%s", L("Lang.Encode.ViewLog")); break;'
assert old in s
s = s.replace(old, 'case ACT_VIEWLOG: dlg_open(m, DK_LOG, LT(m, "预览", "Preview"), L("Lang.Encode.ViewLog"), LT(m, "引擎与编码过程的诊断日志（实时）", "Diagnostic log of the engine and encode process (live)"), NULL); break;', 1)

# 3. test hook
two = '''	  if (getenv("DTS_QUEUE")) { m->dialog = DLG_QUEUE; snprintf(m->dlg_title, sizeof m->dlg_title, "%s", "编码队列"); }
'''
assert two in s
s = s.replace(two + two, '', 1) if (two + two) in s else s.replace(two, '', 1)

# 4. timer hooks
old = '''	if (!G.app || !G.m) return;
	FluxSize fs = flux_window_size(flux_app_window(G.app));'''
assert old in s
s = s.replace(old, '''	if (!G.app || !G.m) return;
	dlg_tick();
	{
		static int boot;
		const char *dd = getenv("DTS_DLG");
		if (dd && boot >= 0 && ++boot > 40) {
			boot = -1;
			handle_act(G.m, !_stricmp(dd, "queue") ? ACT_QUEUE : !_stricmp(dd, "cfg") ? ACT_PREV_CFG : !_stricmp(dd, "cmd") ? ACT_PREV_CMD : ACT_VIEWLOG);
		}
	}
	FluxSize fs = flux_window_size(flux_app_window(G.app));''', 1)
open(p, 'w', encoding='utf-8').write(s)
print('app.c patched')
