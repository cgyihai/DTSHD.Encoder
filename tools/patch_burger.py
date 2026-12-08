import io

base = 'D:/APP_Developer/DTS-HD_Master_Audio_New/DTS-HD_Encoder_C/ui-framework/fluxent-main/src'

# ---- 1. struct fields ----
p = base + '/controls/data/flux_nav_view_data.h'
s = io.open(p, encoding='utf-8').read()
old = """	/* DTS-HD: self-contained slide animation state (selection-driven, rebuild-proof) */"""
assert old in s, 'h1'
s = s.replace(old, """	FluxNavTween           toggle_anim;
	bool                   toggle_was_pressed;
	/* DTS-HD: self-contained slide animation state (selection-driven, rebuild-proof) */""", 1)
io.open(p, 'w', encoding='utf-8').write(s)
print('1. data fields')

# ---- 2. behavior: ease + tick detection ----
p = base + '/controls/behavior/flux_nav_view.c'
s = io.open(p, encoding='utf-8').read()

old = """static float nav_overlay_ease(float t) { return flux_cubic_bezier(t, 0.1f, 0.9f, 0.2f, 1.0f); }"""
assert old in s, 'b1'
s = s.replace(old, old + """

/* DTS-HD: classic easeOutBack - overshoots past the target then settles, spring rebound feel */
static float nav_ease_out_back(float t) {
	float c1 = 1.70158f, c3 = c1 + 1.0f;
	float u  = t - 1.0f;
	return 1.0f + c3 * u * u * u + c1 * u * u;
}""", 1)

old = """	active |= nav_tween_tick(&d->settings_spin, now, flux_ease_out_cubic);
	active |= nav_tick_expand(d, now);"""
assert old in s, 'b2'
s = s.replace(old, """	active |= nav_tween_tick(&d->settings_spin, now, flux_ease_out_cubic);
	/* DTS-HD hamburger squash+rebound: while pressed the snapshot renders full compression
	   directly (instant feedback); on release detected here we spring back with overshoot.
	   The pane animation always follows a toggle click, so these ticks are guaranteed to run. */
	{
		FluxNodeData *tn      = flux_store_find(d->store, d->toggle);
		bool          pressed = tn && tn->state.pressed;
		if (pressed) {
			flux_nav_tween_snap(&d->toggle_anim, 1.0f);
			d->toggle_was_pressed = true;
		}
		else if (d->toggle_was_pressed) {
			d->toggle_was_pressed = false;
			nav_tween_to(&d->toggle_anim, 0.0f, 430.0f);
		}
		active |= nav_tween_tick(&d->toggle_anim, now, nav_ease_out_back);
	}
	active |= nav_tick_expand(d, now);""", 1)
io.open(p, 'w', encoding='utf-8').write(s)
print('2. behavior')

# ---- 3. snapshot field + wiring ----
p = base + '/render/flux_render_snapshot.h'
s = io.open(p, encoding='utf-8').read()
old = """	float       nav_ind_scale;"""
assert old in s, 's1'
s = s.replace(old, """	float       nav_ind_scale;
	float       nav_toggle_c;""", 1)
io.open(p, 'w', encoding='utf-8').write(s)
print('3. snapshot struct')

p = base + '/render/flux_render_snapshot.c'
s = io.open(p, encoding='utf-8').read()
old = """	FluxNavIndicatorFrame indicator = flux_nav_indicator_frame(it, ctx->snap->rtl);"""
assert old in s, 's2'
s = s.replace(old, """	/* DTS-HD: hamburger compression - full squash while pressed (instant), spring-driven value otherwise */
	{
		FluxNodeData *tn      = it->kind == FLUX_NAV_ITEM_TOGGLE ? flux_store_find(d->store, it->node) : NULL;
		bool          pressed = tn && tn->state.pressed;
		s->nav_toggle_c       = it->kind != FLUX_NAV_ITEM_TOGGLE ? 0.0f : pressed ? 1.0f : d->toggle_anim.current;
	}
	FluxNavIndicatorFrame indicator = flux_nav_indicator_frame(it, ctx->snap->rtl);""", 1)
io.open(p, 'w', encoding='utf-8').write(s)
print('4. snapshot wiring')

# ---- 4. draw: scale transform on the toggle icon ----
p = base + '/controls/draw/flux_adv_record.c'
s = io.open(p, encoding='utf-8').read()
old = """	float                  x      = ci.x;
	bool                   ok     = nav_rec_fill(b, ib, FLUX_CORNER_RADIUS, style.fill);
	if (ok && nav_is_vec_icon(snap->u.nav.icon_name)) {
		FluxRect icon = {ci.x, ci.y, FLUX_NAV_ICON_BOX, ci.h};
		ok            = nav_rec_vec_icon(b, &icon, snap->u.nav.icon_name, style.text);
	}
	else if (ok && glyph) {
		FluxRect icon = {ci.x, ci.y, FLUX_NAV_ICON_BOX, ci.h};"""
assert old in s, 'd1'
s = s.replace(old, """	float                  x      = ci.x;
	bool                   ok     = nav_rec_fill(b, ib, FLUX_CORNER_RADIUS, style.fill);
	/* DTS-HD: hamburger squash+rebound - scale the icon horizontally compressed / vertically
	   stretched about its centre; during rebound the overshoot expands slightly past rest */
	float tc = snap->u.nav.nav_toggle_c;
	bool  ts = tc > 0.001f || tc < -0.001f;
	if (ok && ts) {
		FluxRect icon = {ci.x, ci.y, FLUX_NAV_ICON_BOX, ci.h};
		float    sx   = 1.0f - 0.30f * tc;
		float    sy   = 1.0f + 0.12f * tc;
		float    cx   = icon.x + icon.w * 0.5f, cy = icon.y + icon.h * 0.5f;
		XentAffine2 sc = {sx, 0, cx - sx * cx, 0, sy, cy - sy * cy};
		if (xent_dl_pushtransform(b, sc)) {
			if (nav_is_vec_icon(snap->u.nav.icon_name)) ok = nav_rec_vec_icon(b, &icon, snap->u.nav.icon_name, style.text);
			else if (glyph) ok = flux_rec_glyph_wc(b, &icon, glyph, FLUX_NAV_ICON_GLYPH, style.text);
			ok = xent_dl_poptransform(b) && ok;
		}
	}
	else if (ok && nav_is_vec_icon(snap->u.nav.icon_name)) {
		FluxRect icon = {ci.x, ci.y, FLUX_NAV_ICON_BOX, ci.h};
		ok            = nav_rec_vec_icon(b, &icon, snap->u.nav.icon_name, style.text);
	}
	else if (ok && glyph) {
		FluxRect icon = {ci.x, ci.y, FLUX_NAV_ICON_BOX, ci.h};""", 1)
io.open(p, 'w', encoding='utf-8').write(s)
print('5. draw transform')
