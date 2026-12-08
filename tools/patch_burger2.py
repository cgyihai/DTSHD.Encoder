import io

base = 'D:/APP_Developer/DTS-HD_Master_Audio_New/DTS-HD_Encoder_C/ui-framework/fluxent-main/src'

# ---- 1. spring state fields ----
p = base + '/controls/data/flux_nav_view_data.h'
s = io.open(p, encoding='utf-8').read()
old = """	FluxNavTween           toggle_anim;
	bool                   toggle_was_pressed;"""
assert old in s, 'h1'
s = s.replace(old, """	FluxNavTween           toggle_anim;
	bool                   toggle_was_pressed;
	/* DTS-HD spring physics for the hamburger squash (underdamped - organic rebound) */
	float                  toggle_c;
	float                  toggle_v;
	DWORD                  toggle_last;""", 1)
io.open(p, 'w', encoding='utf-8').write(s)
print('1. fields')

# ---- 2. behavior: replace tween block with spring simulation ----
p = base + '/controls/behavior/flux_nav_view.c'
s = io.open(p, encoding='utf-8').read()
old = """	/* DTS-HD hamburger squash+rebound: while pressed the snapshot renders full compression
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
	}"""
assert old in s, 'b1'
s = s.replace(old, """	/* DTS-HD hamburger spring: damped-spring physics toward pressed/released target.
	   Underdamped ratio gives the organic WinUI-like squash-in and rebound-overshoot.
	   The driver is kicked on press from the snapshot path, so ticks run during the hold too. */
	{
		FluxNodeData *tn      = flux_store_find(d->store, d->toggle);
		bool          pressed = tn && tn->state.pressed;
		float         target  = pressed ? 1.0f : 0.0f;
		float         dt      = d->toggle_last ? (float) (now - d->toggle_last) / 1000.0f : 0.016f;
		d->toggle_last = now;
		if (dt > 0.05f) dt = 0.05f;
		if (dt > 0.0f) {
			float k   = 500.0f;  /* stiffness - reaches compression in ~90ms, feels snappy not stiff */
			float dmp = 16.0f;   /* damping ratio ~0.36 - underdamped: rebound overshoots organically */
			float acc = k * (target - d->toggle_c) - dmp * d->toggle_v;
			d->toggle_v += acc * dt;
			d->toggle_c += d->toggle_v * dt;
		}
		if (fabsf(target - d->toggle_c) < 0.0005f && fabsf(d->toggle_v) < 0.005f) {
			d->toggle_c = target;
			d->toggle_v = 0.0f;
		}
		else active = true;
	}"""
, 1)
io.open(p, 'w', encoding='utf-8').write(s)
print('2. spring physics')

# check fabsf availability - math.h usage in file
if 'fabsf' in s and 'math.h' not in s:
    print('note: math.h check needed')
else:
    print('   fabsf ok')

# ---- 3. snapshot: use spring value + kick driver on press ----
p = base + '/render/flux_render_snapshot.c'
s = io.open(p, encoding='utf-8').read()
old = """	/* DTS-HD: hamburger compression - full squash while pressed (instant), spring-driven value otherwise */
	{
		FluxNodeData *tn      = it->kind == FLUX_NAV_ITEM_TOGGLE ? flux_store_find(d->store, it->node) : NULL;
		bool          pressed = tn && tn->state.pressed;
		s->nav_toggle_c       = it->kind != FLUX_NAV_ITEM_TOGGLE ? 0.0f : pressed ? 1.0f : d->toggle_anim.current;
	}
"""
assert old in s, 's1'
s = s.replace(old, """	/* DTS-HD: hamburger compression driven by spring physics; pressing kicks the anim driver
	   so the squash animates smoothly during the hold, not just after release */
	if (it->kind == FLUX_NAV_ITEM_TOGGLE) {
		FluxNodeData *tn      = flux_store_find(d->store, it->node);
		bool          pressed = tn && tn->state.pressed;
		if (pressed && !d->anim_active) flux_nav_anim_start((FluxNavViewData *) d);
		s->nav_toggle_c = d->toggle_c;
	}
""", 1)
io.open(p, 'w', encoding='utf-8').write(s)
print('3. snapshot')

# need flux_nav_anim_start visible - add include of internal header if missing
if 'flux_nav_internal.h' not in s:
    # find include block and add
    import re
    m = re.search(r'#include "([^"]*flux_render_snapshot[^"]*)"', s)
    if m:
        s = io.open(p, encoding='utf-8').read()
        s = s.replace(m.group(0), m.group(0) + '\n#include "../controls/behavior/flux_nav_internal.h"', 1)
        io.open(p, 'w', encoding='utf-8').write(s)
        print('4. include added')
    else:
        print('4. WARN: include anchor not found - check manually')
else:
    print('4. include already present')
