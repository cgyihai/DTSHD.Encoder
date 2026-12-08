import io
p = 'src/ui.c'
s = io.open(p, encoding='utf-8').read()

# --- speaker positions: map height/top channels into the row-1 elevation band ---
# DTS semantics (enc.c): Lh/Rh=DTS_CHCFG_HIGH_LEFT/RIGHT (front height), Lhs/Rhs=HIGH_SIDE (side height),
# Ch=DTS_CHCFG_HIGH_CENTER (center height), Oh=DTS_CHCFG_TOP_CENTER_SRRD (top center overhead).
# Height families never coexist with each other or with Lw/Rw in any single layout, so row 1 is safe.
old = '''	static const struct { const char *n; int r, c; } p[] = {{"L", 0, 0}, {"C", 0, 1}, {"R", 0, 2}, {"Lw", 1, 0}, {"Rw", 1, 2}, {"Ls", 2, 0}, {"Rs", 2, 2}, {"Lss", 2, 0}, {"Rss", 2, 2},
	                                                         {"LFE", 2, 1}, {"Lsr", 3, 0}, {"Rsr", 3, 2}, {"Lrs", 3, 0}, {"Rrs", 3, 2}, {"Lb", 3, 0}, {"Rb", 3, 2}, {"Cs", 3, 1}, {"S", 3, 1}};'''
assert old in s, 'spk_pos'
s = s.replace(old, '''	static const struct { const char *n; int r, c; } p[] = {{"L", 0, 0}, {"C", 0, 1}, {"R", 0, 2}, {"Lw", 1, 0}, {"Rw", 1, 2}, {"Ls", 2, 0}, {"Rs", 2, 2}, {"Lss", 2, 0}, {"Rss", 2, 2},
	                                                         {"LFE", 2, 1}, {"Lsr", 3, 0}, {"Rsr", 3, 2}, {"Lrs", 3, 0}, {"Rrs", 3, 2}, {"Lb", 3, 0}, {"Rb", 3, 2}, {"Cs", 3, 1}, {"S", 3, 1},
	                                                         {"Lh", 1, 0}, {"Rh", 1, 2}, {"Lhs", 1, 0}, {"Rhs", 1, 2}, {"Ch", 1, 1}, {"Oh", 1, 1}};''', 1)

# --- stream page: bottom margin == right margin (32) ---
old = '.padding = {32, 12, 32, 16}, .gap = 12, .align = ST, .fill = false'
assert old in s, 'stream padding'
s = s.replace(old, '.padding = {32, 12, 32, 32}, .gap = 12, .align = ST, .fill = false', 1)

# compensate in the user's log-height estimation: bottom padding grew 16 -> log shorter by 16
old = '	float h = wh - st_body_h(m) - 269.0f;'
assert old in s, 'st_log_h'
s = s.replace(old, '	float h = wh - st_body_h(m) - 285.0f;', 1)

io.open(p, 'w', encoding='utf-8').write(s)
print('patched')
