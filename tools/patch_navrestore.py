import io

base = 'D:/APP_Developer/DTS-HD_Master_Audio_New/DTS-HD_Encoder_C/ui-framework/fluxent-main/src'
p = base + '/controls/behavior/flux_nav_view.c'
s = io.open(p, encoding='utf-8').read()

# 1. re-enable the legacy WinUI stretch+slide machine
old = """	flux_nav_tween_snap(&d->ind_progress, 0.0f);
	if (true) return; /* DTS-HD: legacy travel machine superseded by the selection-driven slide above */
	if (!nav_index_live(prev.item) || !nav_index_live(next.item) || !nav_motion_enabled()) return;"""
assert old in s, 'r1'
s = s.replace(old, """	flux_nav_tween_snap(&d->ind_progress, 0.0f);
	if (!nav_index_live(prev.item) || !nav_index_live(next.item) || !nav_motion_enabled()) return;""", 1)

# 2. remove the custom slide from the frame function - legacy machine handles animation;
#    keep the selection-derived resting state (robustness fix)
old = """	if (!d->ind_progress.active) {
		bool  sel    = (it->kind == FLUX_NAV_ITEM_SETTINGS) ? (d->selected == FLUX_NAV_SETTINGS) : (it->index == d->selected);
		float offset = 0.0f;
		if (sel && d->indanim_from >= 0) {
			float t = (float) (d->indanim_now - d->indanim_start) / NAV_SLIDE_MS;
			if (t < 1.0f) {
				float u = 1.0f - t;
				float e = 1.0f - u * u * u; /* cubic ease-out */
				offset  = d->indanim_travel * (1.0f - e);
			}
		}
		return (FluxNavIndicatorFrame) {.scale = sel ? 1.0f : 0.0f, .offset = offset, .opacity = 1.0f, .in_flyout = fly};
	}"""
assert old in s, 'r2'
s = s.replace(old, """	if (!d->ind_progress.active) {
		bool sel = (it->kind == FLUX_NAV_ITEM_SETTINGS) ? (d->selected == FLUX_NAV_SETTINGS) : (it->index == d->selected);
		return (FluxNavIndicatorFrame) {.scale = sel ? 1.0f : 0.0f, .opacity = 1.0f, .in_flyout = fly};
	}""", 1)

# 3. remove the custom slide driver logic from the tick (legacy machine drives itself)
old = """	d->indicator = next;
	/* DTS-HD slide animation: driven purely off selection changes. Travel is measured once at
	   transition start in a single consistent coordinate space - the difference cancels the
	   window origin, so rebuilds and window state cannot corrupt it. */
	d->indanim_now = now;
	if (d->indanim_shadow != d->selected) {
		int from = d->indanim_shadow;
		d->indanim_shadow = d->selected;
		d->indanim_from   = -1;
		if (from >= 0 && nav_index_live(from) && nav_index_live(d->selected) && from != d->selected) {
			FluxNavIndicator a = nav_indicator_at(d, from);
			FluxNavIndicator b = nav_indicator_at(d, d->selected);
			HWND  hwnd  = flux_window_hwnd(d->window);
			float scale = GetDpiForWindow(hwnd) / 96.0f;
			float trav  = (a.position.y - b.position.y) / scale;
			if (trav > 1.0f || trav < -1.0f) {
				d->indanim_travel = trav;
				d->indanim_from   = d->selected;
				d->indanim_start  = now;
			}
		}
	}
	bool sliding = d->indanim_from >= 0 && (now - d->indanim_start) < (DWORD) NAV_SLIDE_MS;
	if (!sliding) d->indanim_from = -1;
	return d->ind_progress.active || sliding;
}"""
assert old in s, 'r3'
s = s.replace(old, """	d->indicator = next;
	return d->ind_progress.active;
}""", 1)

# 4. slow the legacy animation for verification (will restore after test)
old = '#define NAV_IND_MS           600.0f'
assert old in s, 'r4'
s = s.replace(old, '#define NAV_IND_MS           2000.0f', 1)

io.open(p, 'w', encoding='utf-8').write(s)
print('legacy machine restored, slowed for verification')
