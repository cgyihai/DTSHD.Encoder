import io
p = 'src/ui.c'
s = io.open(p, encoding='utf-8').read()
# file currently has single backslashes (C interprets \t as tab, \o as o) - need doubled
bad = 'm, "D:' + chr(92) + 'out' + chr(92) + 'title.dtshd", TF_OUTPUT)'
good = 'm, "D:' + chr(92)*2 + 'out' + chr(92)*2 + 'title.dtshd", TF_OUTPUT)'
assert bad in s, 'bad not found'
assert good not in s, 'already good'
s = s.replace(bad, good, 1)
io.open(p, 'w', encoding='utf-8').write(s)
print('fixed ok')

# same class of bug may lurk elsewhere - scan for single-backslash paths in C strings
import re
for m in re.finditer(r'"[^"\n]*(?:\\[a-zA-Z])[^"\n]*"', s):
    txt = m.group(0)
    # flag suspicious escapes like \o \t \D inside what looks like a path
    if re.search(r'\\[otDp]', txt) and 'dtshd' in txt.lower() or re.search(r'"[A-Z]:\\[^\\"\n]', txt):
        print('suspect:', txt[:80])
