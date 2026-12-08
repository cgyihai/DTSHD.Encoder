import io
s = io.open('src/ui.c', encoding='utf-8').read()
i = s.find('XtkEl *g3 = sgroup')
j = s.find('XtkEl *g4', i)
seg = s[i:j]
depth = 0
instr = False
esc = False
for ch in seg:
    if esc:
        esc = False
        continue
    if ch == chr(92):
        esc = True
        continue
    if ch == '"':
        instr = not instr
        continue
    if instr:
        continue
    if ch == '(':
        depth += 1
    elif ch == ')':
        depth -= 1
print('unclosed depth at end of g3 block:', depth)
k = seg.rfind(';')
print('tail:', repr(seg[k-40:k+5]))
# append missing closing parens right before the semicolon that ends the g3 statement
if depth > 0:
    abs_k = i + k
    fixed = s[:abs_k] + ')' * depth + s[abs_k:]
    io.open('src/ui.c', 'w', encoding='utf-8').write(fixed)
    print('added', depth, 'closing parens')
