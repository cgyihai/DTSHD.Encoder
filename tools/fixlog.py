p = 'ui-framework/fluxent-main/src/popup/flux_tooltip.c'
s = open(p, encoding='utf-8').read()
bad = 'fprintf(f, "\n");'
good = 'fprintf(f, "%cn");' % chr(92)
assert bad in s, "bad not found"
s = s.replace(bad, good)
open(p, 'w', encoding='utf-8').write(s)
print('fixed')
