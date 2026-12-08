import io, re
p = 'src/ui.c'
s = io.open(p, encoding='utf-8').read()

# merge engine card + toolset card into one module; toolset input below, full width
pat = re.compile(
    r'\t\tscard\(ui, "\\xEE\\xA7\\xB5", TR\(m, "DTS-HD 编码引擎", "DTS-HD encoding engine"\), engdesc,\n'
    r'\t\t\ttip\(ui, btn\(ui, L\("Lang\.Settings\.SaveReconnect"\), ACT_SAVE_RECONNECT, XTK_BUTTON_ACCENT\), m, "Tip\.SaveReconnect"\), NULL\),\n'
    r'\t\tscard\(ui, "\\xEE\\xA2\\xB7", TR\(m, "工具集目录", "Toolset directory"\), TR\(m, "DTS-HD_Tool 所在目录", "Location of DTS-HD_Tool"\),\n'
    r'\t\t\trow\(ui, 6, xtk_kids\(sz\(tip\(ui, tb\(ui, m, NULL, TF_TOOLDIR\), m, "Tip\.ToolDir"\), 470, NAN\), tip\(ui, btn\(ui, L\("Lang\.Common\.Browse"\), ACT_BROWSE_TOOLDIR, XTK_BUTTON_STANDARD\), m, "Tip\.BrowseFolder"\)\)\), NULL\)\)\);'
)
m = pat.search(s)
assert m, 'merge target not found'
new = ('\t\tscard(ui, "\\xEE\\xA7\\xB5", TR(m, "DTS-HD 编码引擎", "DTS-HD encoding engine"), engdesc,\n'
'\t\t\ttip(ui, btn(ui, L("Lang.Settings.SaveReconnect"), ACT_SAVE_RECONNECT, XTK_BUTTON_ACCENT), m, "Tip.SaveReconnect"),\n'
'\t\t\t/* merged module: toolset directory input below the engine row, stretched full width */\n'
'\t\t\tcol(ui, 6, xtk_kids(\n'
'\t\t\t\txtk_text(ui, TR(m, "工具集目录", "Toolset directory"), (XtkTextDesc) {.size = 14, .nowrap = true}),\n'
'\t\t\t\trow(ui, 8, xtk_kids(gr(tip(ui, tb(ui, m, NULL, TF_TOOLDIR), m, "Tip.ToolDir"), 1), tip(ui, btn(ui, L("Lang.Common.Browse"), ACT_BROWSE_TOOLDIR, XTK_BUTTON_STANDARD), m, "Tip.BrowseFolder")))))));')
s = s[:m.start()] + new + s[m.end():]
io.open(p, 'w', encoding='utf-8').write(s)
print('patched')
