p = 'ui-framework/fluxent-main/src/popup/flux_tooltip.c'
s = open(p, encoding='utf-8').read()
old = '''static void tooltip_start_timer(FluxTooltip *tt, UINT delay_ms) {
	tooltip_kill_timer(tt);
	HWND hwnd = flux_window_hwnd(tt->owner);
	if (!hwnd) return;
	tt->timer_id = SetTimer(hwnd, ( UINT_PTR ) tt, delay_ms, tooltip_timer_proc);
}'''
assert old in s, 'anchor missing'
new = '''static void tooltip_start_timer(FluxTooltip *tt, UINT delay_ms) {
	tooltip_kill_timer(tt);
	HWND hwnd = flux_window_hwnd(tt->owner);
	if (!hwnd) return;
	tt->timer_id = SetTimer(hwnd, ( UINT_PTR ) tt, delay_ms, tooltip_timer_proc);
	ttip_log("timer start id=%llu result=%llu", (unsigned long long)(UINT_PTR)tt, (unsigned long long)tt->timer_id);
}'''
s = s.replace(old, new, 1)
# move ttip_log definition before use: it is already near top, fine
open(p, 'w', encoding='utf-8').write(s)
print('patched')
