p = 'ui-framework/fluxent-main/src/app/flux_app.c'
s = open(p, encoding='utf-8').read()

old = '''	if (hovered != XENT_NODE_INVALID)
		flux_tooltip_setrtl(app->tooltip, xent_resolved_dir(app_ctx(app), hovered) == XENT_DIRECTION_RTL);
	flux_tooltip_hover(app->tooltip, hovered, hover_nd, &screen_bounds);
	return changed;'''
assert old in s, 'anchor missing'

new = '''	if (hovered != XENT_NODE_INVALID)
		flux_tooltip_setrtl(app->tooltip, xent_resolved_dir(app_ctx(app), hovered) == XENT_DIRECTION_RTL);
	/* DTS-HD patch: resolve tooltip through ancestor chain. Hit-testing often
	   lands on inner child parts (edit fields, text runs) that carry no tooltip
	   of their own; without the walk the effective node flips between child and
	   parent on micro-jitter and the hover timer never survives. */
	XentNodeId   tip_node = XENT_NODE_INVALID;
	FluxNodeData *tip_nd  = NULL;
	for (XentNodeId n = hovered; n != XENT_NODE_INVALID; n = xent_node_parent(app_ctx(app), n)) {
		FluxNodeData *cand = flux_store_find(app_store(app), n);
		char const   *txt  = NULL;
		if (cand) {
			if (cand->behavior.tooltip_at)
				txt = cand->behavior.tooltip_at(cand->behavior.tooltip_at_ctx, cand->hover_local_x, cand->hover_local_y);
			else if (cand->tooltip_text && cand->tooltip_text [0]) txt = cand->tooltip_text;
		}
		if (txt) {
			tip_node = n;
			tip_nd   = cand;
			break;
		}
	}
	flux_tooltip_hover(app->tooltip, tip_node, tip_nd, &screen_bounds);
	return changed;'''
s = s.replace(old, new, 1)
open(p, 'w', encoding='utf-8').write(s)
print('ancestor walk patched')
