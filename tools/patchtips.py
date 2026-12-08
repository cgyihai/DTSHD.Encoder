import re

# 1. new lang keys
p = 'src/lang_table.c'
s = open(p, encoding='utf-8').read()
anchor = '  {"Tip.AafFile",'
assert anchor in s
add = '''  {"Tip.QueueUp", "\\u4e0a\\u79fb\\u4efb\\u52a1", "Move task up"},
  {"Tip.QueueDown", "\\u4e0b\\u79fb\\u4efb\\u52a1", "Move task down"},
  {"Tip.QueueClearDone", "\\u6e05\\u9664\\u5df2\\u5b8c\\u6210\\u7684\\u4efb\\u52a1", "Clear finished tasks"},
  {"Tip.QueueClear", "\\u6e05\\u7a7a\\u961f\\u5217", "Clear the whole queue"},
'''
# need actual CJK chars, not escapes: build directly
add = '  {"Tip.QueueUp", "上移任务", "Move task up"},\n' \
      '  {"Tip.QueueDown", "下移任务", "Move task down"},\n' \
      '  {"Tip.QueueClearDone", "清除已完成的任务", "Clear finished tasks"},\n' \
      '  {"Tip.QueueClear", "清空队列", "Clear the whole queue"},\n'
s = s.replace(anchor, add + anchor, 1)
open(p, 'w', encoding='utf-8').write(s)
print('lang keys added')

# 2. queue dialog buttons
p2 = 'src/ui.c'
s = open(p2, encoding='utf-8').read()
old = 'XtkEl *bar = row(ui, 6, xtk_kids(btn(ui, "↑", ACT_Q_UP, XTK_BUTTON_STANDARD), btn(ui, "↓", ACT_Q_DOWN, XTK_BUTTON_STANDARD), gr(xtk_spacer(ui), 1),\n\t\tbtn(ui, "清除已完成", ACT_Q_CLEARDONE, XTK_BUTTON_STANDARD), btn(ui, "清除", ACT_Q_CLEAR, XTK_BUTTON_STANDARD), colored_btn(ui, L("Lang.Encode.Stop"), ACT_ABORT, 0xE53935)));'
assert old in s, 'queue bar missing'
new = 'XtkEl *bar = row(ui, 6, xtk_kids(tip(ui, btn(ui, "↑", ACT_Q_UP, XTK_BUTTON_STANDARD), m, "Tip.QueueUp"), tip(ui, btn(ui, "↓", ACT_Q_DOWN, XTK_BUTTON_STANDARD), m, "Tip.QueueDown"), gr(xtk_spacer(ui), 1),\n\t\ttip(ui, btn(ui, "清除已完成", ACT_Q_CLEARDONE, XTK_BUTTON_STANDARD), m, "Tip.QueueClearDone"), tip(ui, btn(ui, "清除", ACT_Q_CLEAR, XTK_BUTTON_STANDARD), m, "Tip.QueueClear"), tip(ui, colored_btn(ui, L("Lang.Encode.Stop"), ACT_ABORT, 0xE53935), m, "Tip.Stop")));'
s = s.replace(old, new, 1)
open(p2, 'w', encoding='utf-8').write(s)
print('queue buttons tipped')
