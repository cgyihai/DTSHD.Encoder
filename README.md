<div align="center">

# 🎬 DTS-HD.Encoder

**纯 C / Win32 实现的 DTS-HD Master Audio 编码图形前端**
*A pure-C / Win32 GUI encoder front-end for DTS-HD Master Audio Suite*

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Version](https://img.shields.io/badge/Version-1.2.0-success.svg)](https://github.com/cgyihai/DTSHD.Encoder/releases)
[![Build](https://github.com/cgyihai/DTSHD.Encoder/actions/workflows/build.yml/badge.svg)](https://github.com/cgyihai/DTSHD.Encoder/actions/workflows/build.yml)
[![Platform](https://img.shields.io/badge/Platform-Windows%2010%20%2F%2011-0078D4.svg)](https://www.microsoft.com/windows)

📦 [下载 / Releases](https://github.com/cgyihai/DTSHD.Encoder/releases) · 📝 [更新日志 / Changelog](CHANGELOG.md)

</div>

---

## 中文说明

DTS-HD.Encoder 是 DTS-HD Master Audio Suite 命令行编码工具的图形化前端，
**纯 C 语言实现**（无 .NET / 无 Electron / 无 WebView），单文件 exe 约 1.4MB，
启动瞬间完成，内存占用极低。

自 v1.2.0 起，本项目由 Avalonia 实现迁移为纯 C 实现（旧版代码存档于
[avalonia-legacy](https://github.com/cgyihai/DTSHD.Encoder/tree/avalonia-legacy) 分支），
UI 基于自研 fluxent/xent 框架（WinUI 3 风格，DirectComposition 渲染）。

### ✨ 特性

- 🎵 **音频编码**：单文件 / 分轨输入，支持全部 32 种 DTS 声道布局（1.0 ~ 7.1 含增高/加宽/矩阵）
- 📐 **声道布局示意图**：实时可视化当前布局的声道物理位置（含 Lh/Rh/Lhs/Rhs 增高带精确定位）
- 🎚️ **完整编码参数**：核心/无损码率、96/24、ES 相移、后置声道衰减、下混矩阵推子（5.1/2.0 LoRo/LtRt）、
  主音频衰减元数据、单声道映射、AAF 元数据、声像、无缝分支
- ⏱️ **时间码**：帧率（含 Drop Frame）、开始/结束、编码区间、参考时间码
- 🛠️ **码流工具**：信息/校验/裁剪/静音/重标记/合并/PBR 分析/原始命令全功能
- 📋 **编码队列**：多任务排队、进度、日志
- 🔍 **自动识别**：WAV 采样率/位宽/声道布局自动检测填充；引擎工具集自动发现
  （exe 放到 `Tool` 文件夹旁或内部即可）
- 🌏 **中英双语**界面、浅色/深色主题
- 🔄 **内置更新检查**

### 📦 使用

1. 从 [Releases](https://github.com/cgyihai/DTSHD.Encoder/releases) 下载最新 zip，解压
2. 将 `DTS-HD_Encoder.exe` 放到你的 DTS-HD 工具集 `Tool` 文件夹**旁边**
   （或直接放进 `Tool` 文件夹内）——引擎自动识别，无需配置
3. 运行即可

> ⚠️ 本软件**不包含、不捆绑**任何受版权保护的 DTS 官方编码二进制程序，
> 仅提供可视化操作逻辑。你需要自备 DTS-HD Master Audio Suite 命令行工具集。

### 🔨 从源码构建

```bat
:: 安装 xmake (https://xmake.io) 后，在仓库根目录：
xmake build
:: 产物：out\DTS-HD_Encoder.exe（单文件，静态链接，无外部依赖）
```

需要 Visual Studio 2022（MSVC）+ Windows SDK。UI 框架源码 vendored 于
`ui-framework/`（fluxent / xent / cwinrt），随仓库一起构建，无需额外依赖。

---

## English

DTS-HD.Encoder is a GUI front-end for the DTS-HD Master Audio Suite command-line
encoder, written in **pure C** (no .NET / Electron / WebView) — a single ~1.4 MB exe
with instant startup and minimal memory footprint.

Since v1.2.0 the project has been rewritten from Avalonia to pure C
(legacy code archived in the
[avalonia-legacy](https://github.com/cgyihai/DTSHD.Encoder/tree/avalonia-legacy) branch),
using the self-contained fluxent/xent UI framework (WinUI 3 style, DirectComposition).

### Features

- Full encode parameter coverage: all 32 DTS channel layouts, lossless/core bitrates,
  96/24, ES phase shift, rear attenuation, downmix matrices (5.1 / 2.0 LoRo/LtRt) with faders,
  primary-audio attenuation metadata, mono mapping, AAF metadata & panning, seamless branching
- Timecode: frame rates incl. drop-frame, start/end, encode range, reference timecode
- Stream tools: info / verify / trim / silence / restripe / join / PBR analysis / raw commands
- Job queue with progress & logs; WAV auto-detection; toolset auto-discovery
- Chinese/English UI, light/dark themes, built-in update checker

### Usage

Download the latest zip from [Releases](https://github.com/cgyihai/DTSHD.Encoder/releases),
place `DTS-HD_Encoder.exe` next to (or inside) the `Tool` folder of your DTS-HD CLI
toolset — the engine is auto-detected.

> ⚠️ This project contains **no** DTS proprietary binaries and is purely a visual
> front-end. You must supply your own DTS-HD Master Audio Suite CLI tools.

### Build from source

```bat
xmake build   :: output: out\DTS-HD_Encoder.exe
```

Requires Visual Studio 2022 (MSVC) + xmake. The UI framework is vendored in
`ui-framework/` and builds with the repo — no other dependencies.

---

## ☕ 支持项目 / Support the project

DTS-HD.Encoder 是作者在业余时间开发的开源项目。如果它为你节省了音频编码的工作时间，
可以考虑请作者喝杯咖啡——每一份支持都是持续更新的动力。谢谢！❤️

*DTS-HD.Encoder is developed in the open, in the author's spare time. If it saves you hours of
encoding work, consider buying the author a coffee — every cup is genuinely appreciated and
keeps the commits coming. Thank you! ❤️*

<table>
<tr>
<th align="center">支付宝 Alipay</th>
<th align="center">微信支付 WeChat</th>
</tr>
<tr>
<td align="center"><img src="docs/donate/alipay.jpg" width="280" alt="支付宝 Alipay"></td>
<td align="center"><img src="docs/donate/weixin.jpg" width="280" alt="微信支付 WeChat"></td>
</tr>
</table>

---

## License

[MIT](LICENSE) — Copyright (c) 2026 cgyihai / linmeng
