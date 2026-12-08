import io

base = 'D:/APP_Developer/DTS-HD_Master_Audio_New/DTS-HD_Encoder_C/ui-framework/fluxent-main/src'

# 1. restore the travel animation
p = base + '/controls/behavior/flux_nav_view.c'
s = io.open(p, encoding='utf-8').read()
old = """	flux_nav_tween_snap(&d->ind_progress, 0.0f);
	if (true) return; /* DTS-HD: no travel animation - the pill snaps inside the selected item (user requirement) */
	if (!nav_index_live(prev.item) || !nav_index_live(next.item) || !nav_motion_enabled()) return;"""
assert old in s, 't1'
s = s.replace(old, """	flux_nav_tween_snap(&d->ind_progress, 0.0f);
	if (!nav_index_live(prev.item) || !nav_index_live(next.item) || !nav_motion_enabled()) return;""", 1)
io.open(p, 'w', encoding='utf-8').write(s)
print('animation restored')

# 2. clip the pill to the item row rect
p2 = base + '/controls/draw/flux_adv_record.c'
s2 = io.open(p2, encoding='utf-8').read()
old2 = """	if (scale == 1.0f && nav->nav_ind_offset == 0.0f) return flux_rec_fill_rounded(b, &pill, radius, fill);
	if (!xent_dl_pushtransform(b, nav_ind_scale_transform(nav, &pill))) return false;
	bool ok = flux_rec_fill_rounded(b, &pill, radius, fill);
	return xent_dl_poptransform(b) && ok;"""
assert old2 in s2, 't2'
new2 = """	/* DTS-HD: clip the pill to the item row rect - the slide/stretch animation must never
	   paint outside the rounded item button (mask behaviour per user requirement) */
	bool ok = xent_dl_pushcliprect(b, flux_rec_xrect(row));
	if (!ok) return false;
	if (scale == 1.0f && nav->nav_ind_offset == 0.0f) ok = flux_rec_fill_rounded(b, &pill, radius, fill);
	else {
		ok = xent_dl_pushtransform(b, nav_ind_scale_transform(nav, &pill));
		if (ok) {
			ok = flux_rec_fill_rounded(b, &pill, radius, fill);
			ok = xent_dl_poptransform(b) && ok;
		}
	}
	return xent_dl_popclip(b) && ok;"""
s2 = s2.replace(old2, new2, 1)
io.open(p2, 'w', encoding='utf-8').write(s2)
print('clip mask added')
