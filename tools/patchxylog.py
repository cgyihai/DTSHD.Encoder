p = 'ui-framework/fluxent-main/src/window/flux_window.c'
s = open(p, encoding='utf-8').read()
old = '''static void window_client_point_from_lparam(HWND hwnd, LPARAM lp, FluxWindow const *win, float *out_x, float *out_y) {
	POINT pt = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
	ScreenToClient(hwnd, &pt);
	float scale = window_dpi_scale(win);
	*out_x      = ( float ) pt.x / scale;
	*out_y      = ( float ) pt.y / scale;
}'''
assert old in s, 'anchor missing'
new = '''static void window_client_point_from_lparam(HWND hwnd, LPARAM lp, FluxWindow const *win, float *out_x, float *out_y) {
	POINT pt = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
	ScreenToClient(hwnd, &pt);
	float scale = window_dpi_scale(win);
	*out_x      = ( float ) pt.x / scale;
	*out_y      = ( float ) pt.y / scale;
	if (GetEnvironmentVariableA("DTS_TIPLOG", NULL, 0)) {
		FILE *f = fopen("D:/tw/tiplog.txt", "a");
		if (f) { fprintf(f, "xy client=(%d,%d) scale=%.3f logical=(%.1f,%.1f)\\n", pt.x, pt.y, scale, *out_x, *out_y); fclose(f); }
	}
}'''
s = s.replace(old, new, 1)
if '#include <stdio.h>' not in s:
    s = '#include <stdio.h>\n' + s
open(p, 'w', encoding='utf-8').write(s)
print('patched')
