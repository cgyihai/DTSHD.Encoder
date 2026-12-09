# DTS-HD Encoder (pure C) — project notes

## Build
- `D:/Tools/xmake/xmake/xmake.exe build` in repo root. Output: `out/DTS-HD_Encoder.exe` (single-file, ~1.4MB).
- Test WAVs live in `D:\tw\` (movie_L/R/C/LFE/Lss/Rss/Lsr/Rsr.wav mono + m8.wav 8ch).

## Test hooks (env vars, read in app_on_start)
- `DTS_SEED` — file whose lines are imported as input files at startup.
- `DTS_SEED_OUT` — output path prefix.
- `DTS_AUTO_START` — if set, start encoding immediately.
- `DTS_LOGFILE` — mirror app log to this file.
- `tools/shot.ps1` — screenshot harness: `-Exe path -Out png -Wait sec -KeepOpen -Keys "click:x,y;wait:ms;wheel:x,y,delta"`. NOTE: it launches its OWN process instance; env vars must be exported in the calling shell. 175% DPI => window captures 2240x1400.

## Engine facts (verified end-to-end)
- DtsJobQueue.exe localhost:4444, frame = 4 ASCII digits length + ANSI payload. Single instance — `taskkill //IM DtsJobQueue.exe //F` before retesting.
- cfg PACKAGE keyword is `DIALOGNORM` (NOT DIALNORM — wrong keyword => Error 8028 "unable to parse configuration file").
- Input files are NOT in the .cfg — they are space-separated quoted paths in the command after `E E`: `E E "in1" "in2" -r1 -s23.976 -t... -f"cfg" -o"outprefix"`.
- Channel order in command = cfg CHANNEL declaration order: L R Lss Rss C LFE Lsr Rsr (core pairs first, then C, LFE, then xch).
- Valid output starts with magic `DTSHDHDR`. Success line in log: `Encode completed successfully.`

## Reference sources of truth
- `D:\APP_Developer\DTS-HD_Master_Audio_New\DTS-HD_Encoder_AvaloniaUI\DTS-HD.Encoder.Avalonia\Services\CfgWriter.cs` — exact cfg format per layout.
- `DtsCommandBuilder.cs` — command line format. `OptionCatalog.cs` — valid values.
- fluxent gallery example: `ui-framework/fluxent-main/examples/gallery_decl/`.

## Known minor issues
- tools/enctest.c harness crashes early (CRT/linkage issue in manual cl build) — unused; test via GUI seed hooks instead.
- Files have mixed LF/CRLF line endings — use the edit tool or verify exact bytes before patching; bash heredoc/python escaping of backslashes caused corruption twice, prefer edit tool.

## Fluxent/xtk 布局关键陷阱（2024 确认，勿再踩坑）

1. **行内 grow 文本测量爆炸（根因级 bug）**: `gr(xtk_text(...), 1)` 放在 row 里时，
   文本在测量阶段按极小宽度换行 → 测量高度巨大 → 行高爆炸 → 整个卡片被撑高，
   视觉上像"卡片垂直均匀拉伸"。**修复**: 单行文本必须加 `.nowrap = true`。
   长路径文本用 nowrap+trim 省略号。textbox 高度固定不受影响。
2. **xtk_spacer 在 row 内 sz() 尺寸不可靠**: 状态圆点改用彩色文本 `"●"` 替代 spacer。
3. **fill 语义反直觉**: card/column 用 `.fill = true` + `.align = ST`(STRETCH) 是紧凑正确的组合
   （encode/settings 页均验证）。列 align 不写或写 0 = START（见 xtk_encode_props.c stack_align）→ 卡片仅自然宽度。
   prop_fill 实现见 flux_host_native_prop.c:266（card: wrap_w 恒 false, wrap_h=!fill）。
4. xent flex 主轴分配为标准 flex 算法（grow 比例分配，无均匀回退）——问题永远在测量阶段。
5. 截图时用户其它窗口（DiskGenius/CrystalDiskInfo 等）可能遮挡：click 前先 `click:300,25`（标题栏）激活窗口。


## Fluxent 布局最终结论（2024-12 第二轮实证，最重要）

**grow/flex 弹性在此框架不可靠，正式采用固定宽度方案**：

1. `xtk_grow` 用于行内元素会横向爆炸：xent flex 测量行内子元素用无限宽度
   （flex_base_main 用 INFINITY 测固有宽），grow 虽经 prop_grow 自动设 basis=0，
   但 fit-content 链（列 fill=false → wrap_content）使容器宽度被内容撑爆，
   视觉上 grow 元素把后续按钮挤出视口。**不要依赖 grow 做响应式**。
2. **正式模式（gallery 同源实证）**：文本框一律 `sz(tb, 固定宽度, NAN)`：
   - 宽卡片行（设置页/码流工具 fr 行）: 620
   - 输入卡片内（700 宽卡片）: 单文件/输出框 480，声道文件行 300
   - 时间码字段: 150，下混矩阵小字段: 62
   - 双列布局: input_card sz 700 + 右列 sz 460（不要 gr(x,3)/gr(x,2)）
   - 页头标题区 sz 500（不要 gr，按钮才能可见）
3. 列/卡片容器: `.fill = true, .align = ST` 配合 scroll 包裹为正确组合（垂直紧凑）。
4. `xtk_spacer` 在行内 sz() 尺寸不可靠（会变宽条挤出后续元素）——行内不要用，
   状态圆点用彩色文本 "●" 替代。
5. 截图验证用 `tools/pwshot.ps1`（PrintWindow，免疫遮挡）：DTS_PAGE 环境变量选初始页
   （0=编码 1=码流 -2=设置），无需点击导航。CopyFromScreen 的 tools/shot.ps1 已弃用。

## 待解决：启动窗口尺寸问题（重要，下轮优先）

- 现象：应用启动窗口为 1294x837 物理像素（175% DPI 下仅 740 逻辑宽），固定宽度布局（需约 1200 逻辑宽）横向溢出——**这可能就是用户看到的"排版混乱"的真正日常形态**。pwshot 的 MoveWindow 放大后一切正常。
- 已尝试无效：on_start 里 MoveWindow（被框架覆盖）；WinMain 首行 SetProcessDpiAwarenessContext（无变化）；on_start 里 SetTimer 600ms 延迟 MoveWindow（winfix_timer, app.c）仍未生效——**原因未查明**。
- 下轮诊断方向：在 winfix_timer 里把 GetDpiForWindow 返回值和 MoveWindow 前后 GetWindowRect 写入文件，确定是 dpi=96 导致不触发、还是 MoveWindow 被还原。检查 exe 是否嵌入了标记 dpiAware 的 manifest（xmake 构建的资源）、fluxent flux_run 是否在 on_start 之后再次 SetWindowPos、以及 WS_EX_NOREDIRECTIONBITMAP/DirectComposition 对 PrintWindow 尺寸的影响。
- 备选方案：直接给 fluxent window_create_hwnd 打补丁修 scale（ui-framework/fluxent-main/src/window/flux_window.c:1161 逻辑看着正确但实际没生效，需查明 GetDpiForSystem 返回值）。

## 本轮已验证（2024-12 第三轮）

- 码流工具 T 命令协议层全部打通：trim ✅(437KB真实输出) silence ✅(+1s静音,1475KB) restripe ✅(C 0) join ✅(正确的领域错误"overlapping region too short"——协议正确，测试文件无重叠是预期) meta 命令发送正确
- 新增测试钩子：DTS_STLOGFILE 环境变量镜像 st_log 到文件（stream tools 诊断必备）
- tools/sttest.py：无人值守 stream-tools 命令验证脚本（用法 python tools/sttest.py join|sil|restripe|meta|pbr）
- tools/pwcap.ps1：捕获已在运行的窗口（PrintWindow）
- 注意：sttest 种子文件必须用 write 工具/代码页安全方式写，路径反斜杠+\t 转义已坑过三次

## 关键澄清：窗口尺寸从来没有 bug（2024-12 第四轮）

- 屏幕是 4K (3840x2160) + 175% 缩放 → 逻辑桌面 2194x1234。应用窗口 2264x1464 物理 = 1294x837 逻辑 ≈ 设计的 1280x800，**完全正确**。
- 之前所有"小窗口溢出"观察都是 **PowerShell 截图进程 dpi-unaware 导致的坐标缩放伪影**（GetWindowRect 返回缩小 1.75 倍的逻辑值）。
- tools/pwcap.ps1、pwshot.ps1、pwscroll.ps1 已注入 SetProcessDpiAwarenessContext(PER_MONITOR_AWARE_V2)，现在捕获真实物理像素，截图可信。
- app.c 保留了 winfix_timer（双向钳制窗口到工作区）作为防御，无害。
- **教训：诊断窗口尺寸问题时，先确认测量进程本身的 DPI awareness，不要信 dpi-unaware 进程的 GetWindowRect。**

## Java 官方源码对比结论（反编译源码/ 目录）

已逐项核对，C 实现与官方一致：
- **引擎命令行**（EncodeCommandEncodeEntry.java）：flags 全部匹配 `-s/-t/-u/-v/-w/-p/-y/-j/-k/-l/-f/-a/-AS/-AL…/-PL…/-o`，包括：`-v/-w` 语义（entire→start/end，partial→from/to）、`-p` 仅在 lossless+autoPBR 时、**帧率空格转下划线**（"29.97 Drop"→"29.97_Drop"，enc.c 已实现）、AAF 衰减/声像 flags。
- **T 命令**（DTSTools.jar.src 各 Panel）：T I/T V/T S/T J/T T/T N/T R/T M/T A/T P 格式逐字一致。
- **下混矩阵**（ConfigTextFileWriter.java setup71_TO_51 等）：INPUT 列顺序 r/l/sr/sl/lfe/c、useCurrent 时行首加 primary 值、Lo/Ro/Lt/Rt 行命名——全部一致。
- **声道自动识别**：官方仅识别严格点后缀 `.L. .R. .C. .LFE. .LF. .Lss. .Rss. .Lsr. .Rsr. .SW.`，我的 recognizer.c 是其超集（额外支持 Left/左/FL 等），无缺口。
- **已知小差异（低优先）**：`-L` folder-based 参数 Java 传 symbolic 布局名，我传整数（FBE 偏好极少用）；Java 有 T K 磁盘空间预检查协议和 T Z 取消命令（我的取消通过 jq_cancel 杀进程实现，等效）。

## 本轮验证通过清单

- 设置持久化 settings.ini 往返 ✅、浅色/深色主题切换 ✅（语言切换已接线）
- 单文件模式 WAV 探测（8ch/24bit/48k/时长自动显示）✅、时间码自动填充 ✅
- 比特流展开器展开渲染（主音频衰减/单声道映射推子）✅
- 新增测试钩子 DTS_EXP=1（启动展开比特流+下混展开器）；tools/qtest.py（端到端编码回归）；单文件种子缩短页面可看到展开器

## 队列对话框已验证 + 新钩子

- 队列对话框（编码队列）端到端验证通过：任务行（选择圈/文件名/状态"完成"）、列头、底部工具栏（上移/下移/清除已完成/清除/终止编码/任务计数）、关闭按钮、模态遮罩全部正确。job 生命周期（提交→进度→完成→状态显示）功能完整。
- 分轨模式 WAV 探测也正确（每行显示 M/24/48000/时长）。
- 新钩子 DTS_QUEUE=1 启动即打开队列对话框；DTS_EXP=1 启动展开比特流+下混展开器。
- PBR 解析 bug 已修复：load_pbr 中残留的 strtok_s 会在首个逗号截断行导致 0 数据点，已删除（验证：正确读出 4 个数据点）。

## 视觉对照修复（2024-12 第五轮）

- **彩色按钮的正确做法**：fluxent 对 ACCENT 样式按钮**忽略**用户背景色（flux_button_record.c `apply_user_background`: `if (is_accent ...) return base`）。必须用 XTK_BUTTON_STANDARD + xtk_style XTK_STYLE_BACKGROUND 才能自定义颜色。已修复：终止编码现为红色 0xE53935、开始编码蓝色 0x0078D4，与参考一致。
- 参考程序可用 pwcap.ps1 直接捕获（进程名 DTS-HD.Encoder.Avalonia），dpi-aware 后无遮挡问题。
- 比特流展开器完整验证：主音频衰减/单声道映射五路推子/AAF元数据/声像/分支点全部正常渲染。
- 参考对比已确认一致：底部操作栏（开始蓝/终止红/队列/预览cfg/预览命令/查看日志/就绪/进度条）、布局图示、双列卡片结构、展开器折叠条。
- 已知小差异（未修）：页头右侧按钮组在宽窗口下不右对齐（grow 右对齐在 xtk 行内不可靠，固定宽度方案的固有妥协）；操作栏有无卡片包裹的细微差别。

## fluxent vendored patches (2025-nav) — framework source IS modified, keep in sync if fluxent updated
All in `ui-framework/fluxent-main/src/`:
1. **Hamburger in pane, not caption** (matches reference: caption has only icon+title):
   - `controls/behavior/flux_nav_view.c`: `nav_make_titlebar` `.show_pane_toggle = false` + `.icon = "img:applogo"`;
     `nav_layout_toggle` no longer zero-sizes when window_title_bar; y adds `nav_titlebar_height(d)`.
   - `controls/behavior/flux_nav_chrome.c` `chrome_header_layout`: `toggle = !top` (was `!top && !window_title_bar`) — reserves 40px toggle row in pane.
   - `controls/behavior/flux_nav_top.c:488`: `flux_titlebar_settoggle(..., false)` — was re-enabling caption toggle after init.
2. **Vector nav icons** `controls/draw/flux_adv_record.c`: `nav_rec_vec_icon()` draws `vec:music` (note: circle+stem+beam)
   and `vec:eq` (5 bars = Material graphic_eq replica) with theme fg color. Used in `nav_rec_left_item`; icon names in ui.c items.
3. **Bitmap titlebar icon** `controls/draw/flux_title_bar_record.c`: `img:applogo` → `%TEMP%\dts_hd_appicon.png` via
   `flux_resource_intern_path` + `xent_dl_drawimg`. `flux_title_bar_data.h` icon_glyph widened 8→16.
   App side: `src/appicon.h` embeds 64x64 PNG (4KB) of res/app.ico; `app_on_start` extracts to `%TEMP%\dts_hd_appicon.png`.
4. `flux_control_draw.h` FLUX_NAV_PANE_EXPANDED 320→240 (reference OpenPaneLength).

## Nav behavior notes
- pane_mode = XTK_NAV_PANE_LEFT_COMPACT: closed = 48px rail; hamburger expands OVERLAY (scrim) not inline push
  (deliberate: our fixed-width layout would clip if pushed; reference uses inline but is responsive).
- Mouse testing: app window is PMv2 dpi-aware. Python clicker must SetProcessDpiAwarenessContext(-4) FIRST,
  then ClientToScreen gives PHYSICAL coords; SetCursorPos+mouse_event then hits correctly. tools/pwclick.py.
  WM_LBUTTON posts land in wrong place (coord space mismatch) — use real mouse input instead.

## Round 2 nav/theme/transition patches (on top of Round 1)
- pane_mode = XTK_NAV_PANE_LEFT (inline push, gallery-style) — user explicitly wanted inline over overlay.
  Layout compressed for 1040px expanded content: input card 700→600, right col 460→368, channel textbox 300→170,
  dur box 100→70, fs 72→60, browse 72→64, output/single textbox 480→400.
- flux_nav_view.c nav_init_data: `pane_force_closed = true` added to start collapsed — PARTIAL: pane still starts
  open at runtime (init order / xtk mount `.pane_open` at flux_control_build.c:930 XTK_PROP_OPEN) — UNRESOLVED,
  user must click hamburger once. Investigate info->pane_open flow next time.
- Theme realtime fix: root element keyed by `root-t%d` theme index in ui.c app_view (TC() colors are baked into
  descs at build time; key change forces full tree rebuild). apply_theme also calls flux_window_setdark +
  flux_theme_systemdark for caption/backdrop.
- Page transitions: page wrapped in xtk_frame with xtk_nav_recommended_transition(m->prev_page, ...) — Model
  gained prev_page field, set in MSG_NAV handler.

## Responsive layout (Round 3)
- resize_timer (700ms, id 43) polls flux_window_size, stores logical width in m->win_w, posts MSG_RESIZE -> view rebuilds.
- ui.c `cw_of(m)` = win_w - 48 rail - 72 padding (min 900). Encode page widths are proportions of cw_of:
  input card 62%, right col 38%-12; channel textbox = cardinner-388ish; output/single textbox formula-based.
  Proportions chosen for 1280-expanded fit (compressed) AND maximized fill.


## 表头对齐问题根治（v11，已验证）

**症状**：声道/位宽/采样率/时长表头相对信息框右偏，窗口化和最大化都错。

**根因**：编码页双列行（输入卡 0.62 + 右列 0.38 + gap 12）宽度之和恰好等于内容宽，
任何舍入都使行溢出 → xent flex 压缩启动 → **文本框/卡片被压缩但行内 nowrap 文本元素
压缩行为不同** → 表头与数据列错位。单纯调表头宽度永远治不好。

**修复**：列比例留 3% 收缩余量（输入卡 0.60 + 右列 0.37，和 < 0.994），flex 永不介入，
表头与数据行用同一 `cw_of()` 公式计算宽度即可在任意窗口尺寸下数学恒等对齐。

**经验**：
1. xent flex 行宽溢出时会压缩"可压缩"元素（文本框）而 nowrap 文本不缩——错位由此而来
2. 表头-数据列对齐的可靠做法：两侧用同一宽度公式 + 总行宽永远小于容器宽（留余量）
3. 行内不要用 `xtk_spacer` 做占位（测量不可靠），用 `sz(xtk_text(ui,""),w,NAN)` 代替


## 导航状态桥接与默认折叠（v18，已验证）

**fluxent 补丁**（`flux_nav_view.c`，升级 fluxent 需同步）：
1. 全局桥 `bool g_flux_nav_pane_open`（line ~759）——导航展开状态的唯一权威来源
2. `nav_set_pane_open` / `nav_set_mode` / 数据初始化（line ~1279）三处同步该全局
3. 删除面板模式赋值时的 `pane_force_closed=false` 重置和 `nav_set_pane_open(d,true)` 强制展开
4. 初始化 `d->pane_open = g_flux_nav_pane_open`（原来是 `mode==EXPANDED` 恒 true → 默认展开的 bug）

**应用侧**：resize_timer 轮询全局状态 → 变化时 MSG_RESIZE 重建；`cw_of()` 按
`nav_open ? 240 : 48` 扣除导航宽度——展开/折叠时内容宽度自适应，表头对齐在两种状态下都正确。

**输入卡片重构**：mode/layrow 移入 head 左列（与扬声器图示并排），消除顶部死区；
声道布局下拉宽度动态 `cw*0.60-418`。右列宽 `cw*0.40-14`（与输入卡 0.60cw + gap12 精确
拼合到 cw-2，贴右边缘且无 flex 压缩）。


## 待办/未验证（v20 收尾时预算耗尽）
- 齿轮图标丢失问题：尝试恢复 settings_item 第二个字段为 "Settings"（icon_name），
  nav_setup_item 第三个参数保持本地化标签——未验证，若齿轮仍缺失需查 footer_host 布局或
  nav_setup_item 参数语义（type==FLUX_NAV_ITEM_SETTINGS 时齿轮由渲染层按类型绘制）
- 用户反映点击设置齿轮会转动——fluxent 内置动画，参考程序无此效果，如需禁用查 nav 动画代码
- 页面三处 padding 已统一为 {32,32,32,24}（上间距=左侧间距）


## 齿轮旋转动画（已实现并验证，WinUI Gallery 同款）

点击设置项导航到设置页时齿轮旋转 360°（600ms，ease-out-cubic）。实现管线：
1. `FluxNavViewData.settings_spin` tween（data 头文件）
2. `flux_nav_apply_selection` 中 settings 选中时 snap 0 + tween_to 1 触发
3. `nav_tick_one` 加 tick；`flux_snap_nav_view_item` 写入 `snapshot.settings_angle`
4. `nav_rec_left_item` 绘制齿轮时用 `xent_dl_pushtransform` 仿射旋转（角度 = tween×2π）
5. settings_item 的 icon_name 字段必须是 "Settings"（`flux_icon_lookup` 按名字查齿轮字形），
   本地化只能改 label 字段/nav_setup_item 第三参，切勿动 icon_name——否则齿轮消失

验证技巧：动画仅 600ms，PrintWindow 连拍跟不上；临时把时长改 3000ms 构建验证后改回。


## 动画流畅度与重叠修复（v24）

**动画高帧率适配**：
- `main.c` WinMain 首行 `timeBeginPeriod(1)`（需 winmm 库）——Windows 默认计时器分辨率
  15.6ms 会让 SetTimer(16ms) 实际间隔抖动到 31ms+ 造成动画卡顿，这是标准修复
- `flux_anim_driver.c` SetTimer 间隔按显示器刷新率自适应：`EnumDisplaySettingsA` 读
  dmDisplayFrequency，>60Hz 时间隔 = max(4, 1000/freq)——120/144Hz 显示器动画更丝滑

**导航展开/折叠卡顿修复**：resize_timer 检测到导航状态变化后**延迟 380ms 再发 MSG_RESIZE**
（等 fluxent 面板动画播完），避免动画中途重建整棵树造成的"卡一下"。

**CJK 文字重叠根治手法**：fluxent 对 CJK 自然宽度文本的测量偏小（字体回退宽度差），
行内后一个元素会叠上前面的文本。对策：所有混排行内的复选框/单选框/标签用 sz() 固定
宽度包装（预估宽度=字符数×14+拉丁×8+控件铬件20+余量）。已修：比特流展开器 a1/a2/a4/
s1/s2/s3 全部行。downmix 展开器同类问题未修（用户未报告，如需同法）。

## Tooltip system (Dec 2024)

### Root cause fix: ancestor walk
Tooltips never appeared although text reached nodes correctly. Cause: hit-testing lands on inner child parts (text runs, edit fields) that carry no tooltip; micro-jitter across child/parent boundaries reset the 800ms hover timer endlessly. Fix in `flux_app.c` `app_update_cursor_and_tooltip`: walk up via `xent_node_parent` to the first ancestor bearing tooltip text, pass THAT node to `flux_tooltip_hover` (DTS-HD patch comment). Hover stability is now keyed on the tipped ancestor — matches WinUI inheritance semantics.

### Other changes
- `FLUX_TOOLTIP_DELAY_MS` 800 → 500 (WinUI standard).
- BF_TIPS / BF_ANIM forced true after `settings_load` in app.c (toggle cards removed from settings page; features are always-on defaults).
- Queue dialog buttons (↑↓/清除已完成/清除/停止) now tipped; keys Tip.QueueUp/QueueDown/QueueClearDone/QueueClear in lang_table.c.

### Debug instrumentation (env-gated, harmless)
`DTS_TIPLOG=1` writes D:/tw/tiplog.txt: settip applications (flux_prop_apply.c), hover/timer/show lifecycle (flux_tooltip.c), pointer coordinate conversion (flux_window.c). Remove if upstream sync needed.

### Input injection testing lessons (Windows, fluxent)
- fluxent input is WM_POINTER*-only; posted WM_MOUSEMOVE does nothing.
- SetCursorPos does NOT reliably generate WM_POINTER events. Use SendInput with MOUSEEVENTF_ABSOLUTE|MOVE|VIRTUALDESK.
- Normalize against REAL screen metrics: this machine is 3840x2160 physical (175% → logical 2194x1234); earlier captures reporting 3440x1440 were logical-scaled. Python must call SetProcessDpiAwarenessContext(-4) FIRST or GetCursorPos/metrics are virtualized.
- Screen-capture verification of tooltips: tooltip popups are separate FluxPopupClass windows — PrintWindow of main window never includes them; enumerate windows or use CopyFromScreen.

## Multi-window dialogs (Dec 2024)

Queue/Preview-cfg/Preview-cmd/View-log are now SEPARATE top-level windows (reference-app style), not in-app overlays.

### fluxent multi-window patches (vendored, flux_window.c)
- Window registry `g_flux_wins[]` + `g_flux_main_win` (first created = main). `flux_window_registry_add/remove`.
- WM_DESTROY only PostQuitMessage for the main window (secondary close no longer kills the app).
- `window_run_iteration` renders ALL registered windows per loop iteration, so secondary windows repaint from the single main message loop.
- fluxent scales cfg width/height by GetDpiForSystem at creation — do NOT scale again in app code.

### App-side (app.c / ui.c)
- `DlgWin` struct (app.h): kind DK_QUEUE/DK_CFG/DK_CMD/DK_LOG, own FluxApp+host+runtime, model = the DlgWin itself.
- `dlg_open` (app.c): per-kind singleton; reopening focuses existing; owner=main window; centered over main; theme+backdrop follow main (`dlg_apply_theme_all` called from apply_theme).
- `dlg_update`: ACT_DLG_CLOSE closes window; ACT_DLG_COPY copies text to clipboard (CF_UNICODETEXT); other actions forwarded to main `app_update` + main refresh.
- `dlg_tick` (called from the 40ms resize_timer): frees closed windows (xtk_rt_destroy→flux_host_destroy→flux_app_destroy order), posts refresh to queue every 250ms, log only when length changed. Log/cfg content uses Consolas xtk_text inside scroll card.
- Test hook: DTS_DLG=queue|cfg|cmd|log opens the dialog ~1.6s after launch.
- Verified: close dialog → main alive, teardown no crash; window sizes DPI-correct (1564x1149 physical at 175%).

### Nav collapse blank fix
Collapse now rebuilds content immediately (no 300ms wait) — wide content is clipped by the shrinking pane instead of leaving a blank strip; expand still waits out the animation. Poll interval 150ms→40ms.

## Layout polish round (patch_ui5.py)
- Startup: winfix_timer now ShowWindow(SW_MAXIMIZE) — app starts maximized (user request). Must stay delayed; framework positions window after on_start.
- Speaker diagram: fixed 22x22 rounded squares (radius 5), card 118x122, title centered width 118.
- Action bar: NOT wrap anymore — row with empty-text grow spacer; queue/preview buttons LEFT, start/stop RIGHT.
- Stream tools input rows: textboxes use gr(...,1) grow so browse/action buttons sit flush right.
- Settings toolset dir textbox width 470.

## Window creation centering + escape bug (Dec 2024)
- fluxent window_create_hwnd now clamps to work area and centers AT CREATION (was CW_USEDEFAULT cascade) - no more startup jump/flash. winfix_timer is now a no-op one-shot.
- Output row textbox: wide fill (cw*0.6-156) up to browse button; browse aligns with channel rows at right edge.
- C string escape trap: "D:\out\title.dtshd" with single backslashes compiled \t into a TAB. Always double backslashes in path literals. tools/fixbs.py has a scanner pattern.

## StreamTools 日志吸底布局（2026-06-13 实证）
- 目标工程是纯 C 版 `DTS-HD_Encoder_C`；WinUI3/XAML 版不是用户截图目标，改布局前先确认。
- fluxent/xent 的 `xtk_scroll` 只按内容自然高度测量，不能像 XAML `*` 行一样把剩余高度分配给子控件；StreamTools 日志不能靠 grow/fill 吸底。
- 已在 Model 增加 `win_h`，`resize_timer` 用与 `win_w` 相同的 DPI 换算跟踪逻辑高度，宽/高变化都触发 `MSG_RESIZE` 重建声明式 UI。初始值应与 `main.c` 窗口配置一致：1440x940。
- `ui.c::st_log_h` 显式计算日志 textbox 高度：`win_h - st_body_h(tab) - 269`，运行中进度条再减 12，最小 120。`st_body_h` 是按 PrintWindow 像素测量校准的每页操作卡片高度，不是理论精确值；修改卡片 padding/gap/行高后必须用截图重新校准。
- PBR 曲线区已从 280 收窄到 180，bar 缩放高度 250→140。追加合并每新增一行按 32 逻辑像素增量（行 24 + col gap 8），不要沿用早期误估的 46。
- 测试钩子新增 `DTS_ST_TAB=<0..10>`，配合 `DTS_PAGE=1` 可直接打开指定 StreamTools 页签。批量截图后用像素扫描日志底色末尾距窗口底部的距离校准；本机 175% DPI 下各页收敛到约 68-73 物理像素，这个距离包含日志卡片底部 padding、页面 padding 和窗口边框。
- 验证截图：`shots/after_stream.png`、`shots/after_stream_pbr.png`、`shots/check2_t*.png`。最终 `xmake build` 通过；`src/ui.c` 既有多条 C4090 const warning 与本次布局无关。

## Titlebar metrics (Dec 2024)
- FLUX_TB_ICON 16->20, FLUX_TB_TEXT_SIZE 12->13 (reference app proportions).
- Icon placement: with no back/toggle, x forced to ~client 0-1 (flux_titlebar_layout in flux_title_bar_data.h). NOTE: the client area has a ~7 logical px left frame-border offset, so client x=0 renders as ~7 logical visual margin - matches the vertical (32-20)/2=6 safe margin. Do NOT use (h-icon)/2 for horizontal - it double-counts the frame offset.
- PrintWindow captures include this frame offset - pixel measurements from capture edge are shifted ~12 physical px at 175% DPI horizontally but NOT vertically (extended frame removes top border).

## Speaker diagram channel semantics (from enc.c DTS_CHCFG mappings)
- Lh/Rh = DTS_CHCFG_HIGH_LEFT/RIGHT (front height), Lhs/Rhs = HIGH_SIDE_LEFT/RIGHT (side height)
- Ch = DTS_CHCFG_HIGH_CENTER, Oh = DTS_CHCFG_TOP_CENTER_SRRD (overhead), Cs = SRRD_CENTER
- Diagram rows: row0=front(L/C/R), row1=elevation band(Lw/Rw/Lh/Rh/Lhs/Rhs/Ch/Oh - never coexist), row2=side(Ls/Lss/LFE), row3=rear(Lsr/Lb/Cs/S)
- Empty rows are skipped (no blank bands); card height computed from visible row count

## Nav indicator pill fix (Dec 2024)
- flux_nav_indicator_frame: resting pill visibility derived from d->selected directly, NOT the stored indicator state machine (goes stale across tree rebuilds -> pill vanished or rendered stretched outside items).
- nav_indicator_transition: travel animation disabled (`if (true) return`) - pill snaps inside the selected item. WinUI slide/stretch animation was rendering as a long blue line outside the items because positions/states desynced in this rebuild-heavy app.
- Pill x inset +5px inside the item rounded rect (flux_nav_indicator_rect).

## Nav indicator animation - final design (Dec 2024)
- fluxent's ORIGINAL legacy travel machine (nav_indicator_transition/ind_progress, NAV_IND_MS=600ms, WinUI stretch+slide) is ACTIVE - user wants this exact effect. Do NOT replace it.
- The original artifact (long blue line outside items) is fixed purely by CLIPPING: nav_rec_item_indicator wraps pill drawing in xent_dl_pushcliprect(row) - the stretch/travel can never paint outside the item's rounded rect. During gap travel the pill is masked invisible, then slides into the target button.
- flux_nav_indicator_frame resting state (ind_progress inactive) derives visibility from d->selected directly, not the stored indicator machine state - self-heals across tree rebuilds (prevents the pill-vanished-forever state).
- Leftover unused fields indanim_* in FluxNavViewData are harmless remnants of a rejected custom slide.
- Verification trick: temporarily set NAV_IND_MS to 2000 and grab screen frames with PIL ImageGrab in one python process (~90ms/frame) - PrintWindow/pwcap.ps1 subprocess captures are far too slow (100ms+ startup each) to catch a 600ms animation.

## Hamburger squash+rebound animation (Dec 2024)
- WinUI-style press feedback on the nav toggle: horizontal squash while pressed, spring rebound (easeOutBack overshoot) on release, 430ms.
- Implementation: FluxNavViewData.toggle_anim tween (compression 0..1; zero-init = rest). While pressed the SNAPSHOT renders compression=1 instantly (nav_toggle_c in flux_render_snapshot.c) - instant feedback needs no anim driver. Release is detected in nav_tick_one (guaranteed to run because every toggle click starts the pane animation) -> tween back to 0 with nav_ease_out_back.
- Draw: scale transform about icon centre in nav_rec_left_item (flux_adv_record.c, search "hamburger squash") - scaleX = 1-0.30c, scaleY = 1+0.12c; rebound overshoot (c negative) expands slightly past rest width.

## Hamburger spring physics v2 (Dec 2024)
- Replaced the stiff snap+tween with damped-spring physics: state toggle_c/toggle_v/toggle_last in FluxNavViewData, integrated in nav_tick_one (stiffness k=500, damping=16, ratio~0.36 underdamped). Target 1 pressed / 0 released. Squash-in ~90ms WITH oscillation settle, release rebounds with organic overshoot - no instant snapping anywhere.
- Driver kick: snapshot path calls flux_nav_anim_start when toggle pressed && !anim_active - ticks run during the hold (previously the driver only ran post-click, forcing the ugly instant-compress hack).
- Snapshot reads d->toggle_c directly (no pressed?1:tween branching). dt clamped to 50ms.

## Nav toggle/item spacing fix (Dec 2024)
- Hamburger toggle is absolutely positioned (not in flex flow); items_scroll top had no compensation for it - first nav item touched/overlapped the toggle. Fix: +6 logical px in nav_set_pane_padding top insets. Now toggle->item1 pitch = 40 logical = item pitch (36+4 gap), verified by pixel measurement (glyph center-to-center distances equal).

## Toolset auto-detection (Dec 2024)
- default_tool_dir in app.c now checks the exe dir ITSELF first (DtsJobQueue.exe next to the exe) - covers "user drops GUI into the CLI folder". Then falls through to Tool\, ..\Tool, ..\..\Tool, DTS-HD_Tool, ..\..\..\Tool subfolders as before. When auto-detection succeeds it takes priority over the saved ToolDir.

## Module right-edge alignment + transition amplitude (Dec 2024)
- Encode page cols row: right column changed from fixed sz(cw*0.4-14) to gr(...,1.0f) - grows to fill exact available width, so right edges of cards/expanders/action bar always pixel-align regardless of cw_of estimation accuracy. Input card left at cw*0.6 fixed.
- Page transition amplitude reduced to ~1/3 in flux_motion_frame.c: entrance ty 140->48, slide_x 150/200->56/64, slide_bottom 200->64. Animation kept, just subtler.

## 性能实测基线与优化（2026-12 第五轮，DTS_PERF/frametest 实证）

**实测基线**（4K/175%/144Hz 机器）：
- 启动到窗口可见 ~320ms（tools/starttime.py）；视图构建本身 0.0-0.4ms/次（xtk 描述符树极廉价）
- 页面切换动画 100-120fps 连续渲染（tools/frametest.py + DTS_NAVTEST=1 钩子自动切换测量）——动画无掉帧
- 编码进度更新仅 1Hz，重建无压力

**已实施优化**：
- resize_timer 40ms→100ms：空闲 CPU 从 0.39% 降至 0.00%（计数器常数 boot>16、navtest 15/12 已按比例调整）
- 启动时用 flux_window_size 实测值初始化 win_w/win_h（在 on_start 里、定时器启动前）

**内存/泄漏结论**：反复页面切换下句柄/GDI/USER 全部稳定（GetProcessHandleCount+GetGuiResources 实证），
内存阶梯式增长是分配器/arena 高水位行为（xtk 用 arena 分配，xtk_ui_begin 每次重建 reset），
**无泄漏**，无需追查。验证方法：预热 50s 后连续测量，阶梯仅在偶发时跃迁一次后长期平稳。

**悬浮提示本地化（重要模式）**：fluxent 内硬编码英文字符串的修复方式——
- `g_flux_nav_settings_label`（已有）/ `g_flux_nav_close_tip` / `g_flux_nav_back_tip`（本次新增）全局指针，
  在 ui.c app_view 里按 SF_LANG 设置中文/英文，fluxent 侧判空回退英文
- 修复点：flux_nav_chrome.c chrome_settings_tip（原来硬编码 "Settings"）、flux_nav_view.c nav_make_back_button
- 语言键自查：python 对比 ui.c 的 Tip.*/Lang.* 键与 lang_table.c——当前 71 个 Tip 键全部齐全无缺失

**新增测试工具**：
- tools/frametest.py：DTS_NAVTEST 钩子驱动的转场帧率测量（屏幕区域 BitBlt 高速抓取）
- tools/starttime.py：启动耗时测量
- DTS_NAVTEST=1 环境变量：启动后每 ~1.2s 自动在页面 0/1 间切换（无需点击的动画测试钩子）
- DTS_PERF=路径：view build 耗时+时间戳写入该文件

**教训**：BitBlt 窗口 DC 抓不到 DirectComposition 内容（frametest 初版全黑），必须抓屏幕 DC 对应区域。

## 彩色按钮对比色文本 + 绿色开始按钮（2026-12 第六轮）

**fluxent 补丁**（flux_button_record.c，升级框架需同步）：
- 新增 `contrast_text_for_fill()` / `user_bg_applies()`：用户自定义背景的标准按钮，
  文本颜色按背景亮度自动选黑/白（weighted sRGB luminance 阈值 0.5）——
  解决浅色主题下彩色按钮黑字看不清的问题
- 补丁点在 button_paint_chrome 的 apply_user_background 之后（唯一渲染入口，
  dropdown 路径不受影响）；显式设置了 label_color（u.button.text_color）的按钮优先用显式值

**应用侧**：开始编码按钮蓝色 0x0078D4 → 绿色 0x107C10。深浅主题均验证白字清晰。

**settings.ini 陷阱**：应用退出时回写设置——多实例/测试实例退出会覆盖用户配置。
测试改主题后必须恢复；ToolDir 也一样会被最后退出的实例改写。
