import io

# ---- 1. cols row: right column grows to fill exact width - right edges always align ----
p = 'D:/APP_Developer/DTS-HD_Master_Audio_New/DTS-HD_Encoder_C/src/ui.c'
s = io.open(p, encoding='utf-8').read()
old = 'sz(col(ui, 12, xtk_kids(enc_settings_card(ui, m), timecode_card(ui, m))), cw_of(m) * 0.40f - 14.0f, NAN)'
assert old in s, 'c1'
s = s.replace(old, 'gr(col(ui, 12, xtk_kids(enc_settings_card(ui, m), timecode_card(ui, m))), 1.0f)', 1)
io.open(p, 'w', encoding='utf-8').write(s)
print('1. right column flexible - module right edges always align')

# ---- 2. reduce transition amplitude (~1/3 of original, animation kept) ----
p2 = 'D:/APP_Developer/DTS-HD_Master_Audio_New/DTS-HD_Encoder_C/ui-framework/fluxent-main/src/motion/flux_motion_frame.c'
s2 = io.open(p2, encoding='utf-8').read()
# entrance vertical travel 140 -> 48
n1 = s2.count('140.0f')
s2 = s2.replace('140.0f', '48.0f')
# slide_x 150/200 -> 56/64
s2 = s2.replace('150.0f', '56.0f')
s2 = s2.replace('200.0f', '64.0f')
io.open(p2, 'w', encoding='utf-8').write(s2)
print(f'2. transition amplitude reduced (entrance 140->48 was x{n1}, slide_x 150->56, slide_bottom 200->64)')
