import re

# ---------------- app.h ----------------
p = 'src/app.h'
s = open(p, encoding='utf-8').read()
s = s.replace('ACT_ST_PBR, ACT_ST_RAW, ACT_ST_CANCEL, ACT_ST_ADDROW,', 'ACT_ST_PBR, ACT_ST_RAW, ACT_ST_CANCEL, ACT_ST_ADDROW, ACT_DLG_CLOSE, ACT_DLG_COPY,', 1)
assert 'ACT_DLG_CLOSE' in s
s = s.replace('enum { DLG_NONE, DLG_PREVIEW, DLG_QUEUE, DLG_INFO, DLG_CONFIRM };',
              'enum { DLG_NONE, DLG_PREVIEW, DLG_QUEUE, DLG_INFO, DLG_CONFIRM };\nenum { DK_QUEUE, DK_CFG, DK_CMD, DK_LOG, DK_COUNT };', 1)
anchor = 'void   app_update(void *model, XtkMsg msg);'
assert anchor in s
s = s.replace(anchor, anchor, 1)
# DlgWin struct after Model typedef end: append before app_view decl
anchor2 = 'XtkEl *app_view(XtkUi *ui, void *model);'
assert anchor2 in s
s = s.replace(anchor2, anchor2 + '''

/* 独立弹窗（队列 / 预览 / 日志）：每个都是单独的 FluxApp 窗口 */
typedef struct DlgWin {
	struct Model *m;
	int      kind;
	char     heading[160], sub[200];
	wchar_t  wtitle[160];
	char    *text;
	FluxApp *app;
	XtkHost *host;
	XtkRt   *rt;
	HWND     hwnd;
	size_t   last_len;
} DlgWin;
XtkEl *dlgwin_view(XtkUi *ui, void *model);''', 1)
open(p, 'w', encoding='utf-8').write(s)

# ---------------- ui.c ----------------
p = 'src/ui.c'
s = open(p, encoding='utf-8').read()

# 1. queue_content -> queue_list
i0 = s.index('static XtkEl *queue_content(XtkUi *ui, const Model *m) {')
i1 = s.index('static XtkEl *dialogs(XtkUi *ui, const Model *m);', 0) if False else s.index('static XtkEl *dialogs(XtkUi *ui, const Model *m) {')
old_q = s[i0:i1]
new_q = '''static XtkEl *queue_list(XtkUi *ui, const Model *m, int *pn) {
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
'''
s = s[:i0] + new_q + s[i1:]

# 2. dialogs(): drop PREVIEW / QUEUE branches
old_d = s[s.index('\tXtkEl *content;\n\tif (m->dialog == DLG_PREVIEW) {'):s.index('\telse {\n\t\td.primary = "确定";')]
s = s.replace(old_d, '\tXtkEl *content;\n\tif (0) { content = NULL; }\n', 1)

# 3. dlgwin_view before app_view
dv = '''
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
			for (const char *p = all; *p; p++) if (*p == '\\n') lines++;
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

'''
anchor = 'XtkEl *app_view(XtkUi *ui, void *model) {'
assert anchor in s
s = s.replace(anchor, dv + anchor, 1)
open(p, 'w', encoding='utf-8').write(s)
print('ui/app.h patched')
