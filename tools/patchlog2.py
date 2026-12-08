p = 'ui-framework/fluxent-main/src/host/flux_prop_apply.c'
s = open(p, encoding='utf-8').read()
old = '''void flux_prop_node_tooltip(FluxStore *store, XentNodeId id, char const *text) {
	FluxNodeData *nd = node_for_visual_setter(store, id);
	if (!nd) return;
	flux_str_replace(&nd->tooltip_text, text);
}'''
assert old in s, 'anchor missing'
new = '''void flux_prop_node_tooltip(FluxStore *store, XentNodeId id, char const *text) {
	FluxNodeData *nd = node_for_visual_setter(store, id);
	if (GetEnvironmentVariableA("DTS_TIPLOG", NULL, 0)) {
		FILE *f = fopen("D:/tw/tiplog.txt", "a");
		if (f) { fprintf(f, "settip node=%d text=%.40s\\n", (int)id, text ? text : "(null)"); fclose(f); }
	}
	if (!nd) return;
	flux_str_replace(&nd->tooltip_text, text);
}'''
s = s.replace(old, new, 1)
if '#include <stdio.h>' not in s:
    s = '#include <stdio.h>\n' + s
open(p, 'w', encoding='utf-8').write(s)
print('patched prop_apply')
