import io

base = 'D:/APP_Developer/DTS-HD_Master_Audio_New/DTS-HD_Encoder_C/ui-framework/fluxent-main/src'

# ---- 1. add anim state fields to FluxNavViewData ----
p = base + '/controls/data/flux_nav_view_data.h'
s = io.open(p, encoding='utf-8').read()
old = """	bool                   ind_layout_pending;"""
assert old in s, 'h1'
s = s.replace(old, """	bool                   ind_layout_pending;
	/* DTS-HD: self-contained slide animation state (selection-driven, rebuild-proof) */
	int                    indanim_from;
	int                    indanim_shadow;
	float                  indanim_travel;
	DWORD                  indanim_start;
	DWORD                  indanim_now;""", 1)
io.open(p, 'w', encoding='utf-8').write(s)
print('1. struct fields added')

# ---- 2. behavior: drive animation in tick, render offset in frame ----
p = base + '/controls/behavior/flux_nav_view.c'
s = io.open(p, encoding='utf-8').read()

# constant
old = '#define NAV_IND_MS           600.0f'
assert old in s, 'b0'
s = s.replace(old, old + '\n#define NAV_SLIDE_MS         250.0f', 1)

# tick: detect selection change, measure travel once, keep driver alive while animating
old = """	d->indicator = next;
	return d->ind_progress.active;
}"""
assert old in s, 'b1'
s = s.replace(old, """	d->indicator = next;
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
}""", 1)

# frame: resting branch renders the slide offset for the selected item
old = """	if (!d->ind_progress.active) {
		bool sel = (it->kind == FLUX_NAV_ITEM_SETTINGS) ? (d->selected == FLUX_NAV_SETTINGS) : (it->index == d->selected);
		return (FluxNavIndicatorFrame) {.scale = sel ? 1.0f : 0.0f, .opacity = 1.0f, .in_flyout = fly};
	}"""
assert old in s, 'b2'
s = s.replace(old, """	if (!d->ind_progress.active) {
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
	}""", 1)

# disable the legacy travel machine (superseded - it produced the out-of-item stretch artifact)
old = """	flux_nav_tween_snap(&d->ind_progress, 0.0f);
	if (!nav_index_live(prev.item) || !nav_index_live(next.item) || !nav_motion_enabled()) return;"""
assert old in s, 'b3'
s = s.replace(old, """	flux_nav_tween_snap(&d->ind_progress, 0.0f);
	if (true) return; /* DTS-HD: legacy travel machine superseded by the selection-driven slide above */
	if (!nav_index_live(prev.item) || !nav_index_live(next.item) || !nav_motion_enabled()) return;""", 1)

io.open(p, 'w', encoding='utf-8').write(s)
print('2. behavior patched')
