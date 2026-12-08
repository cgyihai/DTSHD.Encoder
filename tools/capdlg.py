import ctypes, ctypes.wintypes as wt, sys
u = ctypes.windll.user32
title = sys.argv[1] if len(sys.argv) > 1 else '预览'
out = sys.argv[2] if len(sys.argv) > 2 else 'shots/dlg.png'
res = []
EP = ctypes.WINFUNCTYPE(ctypes.c_bool, wt.HWND, wt.LPARAM)
def cb(hwnd, lp):
    t = ctypes.create_unicode_buffer(128)
    u.GetWindowTextW(hwnd, t, 128)
    if u.IsWindowVisible(hwnd) and t.value == title:
        res.append(hwnd)
    return True
u.EnumWindows(EP(cb), 0)
if not res:
    print('window not found:', title)
    raise SystemExit(1)
h = res[0]
r = wt.RECT()
u.GetWindowRect(h, ctypes.byref(r))
w, hh = r.right - r.left, r.bottom - r.top
print('rect size', w, hh)
import subprocess
ps = f'''
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class PC2 {{
  [DllImport("user32.dll")] public static extern bool PrintWindow(System.IntPtr h, System.IntPtr hdc, uint flags);
}}
"@
$bmp = New-Object System.Drawing.Bitmap {w}, {hh}
$g = [System.Drawing.Graphics]::FromImage($bmp)
$hdc = $g.GetHdc()
[PC2]::PrintWindow([System.IntPtr]{h}, $hdc, 2) | Out-Null
$g.ReleaseHdc($hdc)
$bmp.Save('D:/APP_Developer/DTS-HD_Master_Audio_New/DTS-HD_Encoder_C/{out.replace(chr(92), '/')}')
Write-Output saved
'''
subprocess.run(['powershell', '-Command', ps], capture_output=True)
print('captured', out)
