import os
base = 'ui-framework/fluxent-main/src/window/'

# ---- flux_window.c ----
p = base + 'flux_window.c'
s = open(p, encoding='utf-8').read()

# registry + main window pointer
anchor = 'static bool             class_registered  = false;'
assert anchor in s
s = s.replace(anchor, anchor + '''
/* DTS-HD patch: multi-window support. The first created window is the "main" window (owns the quit loop);
   every registered window gets rendered by the single message loop. */
#define FLUX_MAX_WINDOWS 8
static FluxWindow *g_flux_wins [FLUX_MAX_WINDOWS];
static FluxWindow *g_flux_main_win = NULL;
void flux_window_registry_add(FluxWindow *w) {
	if (!g_flux_main_win) g_flux_main_win = w;
	for (int i = 0; i < FLUX_MAX_WINDOWS; i++) if (!g_flux_wins [i]) { g_flux_wins [i] = w; return; }
}
void flux_window_registry_remove(FluxWindow *w) {
	for (int i = 0; i < FLUX_MAX_WINDOWS; i++) if (g_flux_wins [i] == w) g_flux_wins [i] = NULL;
}
''', 1)

# WM_DESTROY: only main window quits
old = '''		flux_tray_destroy_window(m->win);
		PostQuitMessage(0);'''
assert old in s
s = s.replace(old, '''		flux_tray_destroy_window(m->win);
		flux_window_registry_remove(m->win);
		if (m->win == g_flux_main_win) PostQuitMessage(0);''', 1)

# run iteration: render all windows
old = '''	bool animating = flux_anim_frame();
	window_render_if_requested(win);
	if (!animating && !win->render_requested)'''
assert old in s
s = s.replace(old, '''	bool animating = flux_anim_frame();
	bool any_req   = false;
	for (int i = 0; i < FLUX_MAX_WINDOWS; i++) {
		FluxWindow *w = g_flux_wins [i];
		if (!w || w == win) continue;
		window_render_if_requested(w);
		if (w->render_requested) any_req = true;
	}
	window_render_if_requested(win);
	if (!animating && !win->render_requested && !any_req)''', 1)

# register at create
old = '''	win->render_requested = true;
	*out                  = win;
	return S_OK;'''
assert old in s
s = s.replace(old, '''	win->render_requested = true;
	*out                  = win;
	flux_window_registry_add(win);
	return S_OK;''', 1)
open(p, 'w', encoding='utf-8').write(s)

# ---- flux_window_api.c ----
p = base + 'flux_window_api.c'
s = open(p, encoding='utf-8').read()
old = '''void flux_window_destroy(FluxWindow *win) {
	if (!win) return;'''
assert old in s
s = s.replace(old, '''void flux_window_registry_remove(FluxWindow *w);
void flux_window_destroy(FluxWindow *win) {
	if (!win) return;
	flux_window_registry_remove(win);''', 1)
open(p, 'w', encoding='utf-8').write(s)
print('multiwin patched')
