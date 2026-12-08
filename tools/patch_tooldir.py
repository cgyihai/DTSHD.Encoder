import io

p = 'D:/APP_Developer/DTS-HD_Master_Audio_New/DTS-HD_Encoder_C/src/app.c'
s = io.open(p, encoding='utf-8').read()

anchor = 'const char *rel[] = {"Tool",'
idx = s.find(anchor)
assert idx > 0, 'anchor'
# find the line "out[0] = 0;" right after and insert the exe-dir check after it
ins_after = 'out[0] = 0;'
j = s.find(ins_after, idx)
assert j > 0
j += len(ins_after)

patch = '''
	/* GUI exe placed directly inside the CLI toolset folder - the exe dir itself is the toolset */
	char *q0 = path_join(e, "DtsJobQueue.exe");
	if (path_exists(q0)) { snprintf(out, cap, "%s", e); free(q0); free(e); return; }
	free(q0);'''

s = s[:j] + patch + s[j:]
io.open(p, 'w', encoding='utf-8').write(s)
print('exe-dir candidate added')
