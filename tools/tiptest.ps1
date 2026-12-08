# Post WM_MOUSEMOVE to app window at client coords, then detect FluxPopupClass windows
param([int]$X = 437, [int]$Y = 205, [int]$WaitMs = 1500)
Add-Type @"
using System;
using System.Runtime.InteropServices;
using System.Text;
public class TT {
  [DllImport("user32.dll")] public static extern bool PostMessageW(System.IntPtr h, uint msg, System.IntPtr w, System.IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, System.IntPtr l);
  [DllImport("user32.dll")] public static extern int GetClassNameW(System.IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(System.IntPtr h);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(System.IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(System.IntPtr h, out uint pid);
  public delegate bool EnumProc(System.IntPtr h, System.IntPtr l);
  public struct RECT { public int Left, Top, Right, Bottom; }
}
"@
$p = Get-Process -Name 'DTS-HD_Encoder' -ErrorAction SilentlyContinue
if (-not $p) { Write-Output "app not running"; exit 1 }
$h = $p.MainWindowHandle
$lp = [System.IntPtr](($Y -shl 16) -bor ($X -band 0xFFFF))
# move in small steps to simulate real hover
for ($i = 0; $i -lt 5; $i++) {
  $sx = $X - 40 + $i * 10
  $lp2 = [System.IntPtr](($Y -shl 16) -bor ($sx -band 0xFFFF))
  [TT]::PostMessageW($h, 0x0200, [System.IntPtr]::Zero, $lp2) | Out-Null
  Start-Sleep -Milliseconds 30
}
[TT]::PostMessageW($h, 0x0200, [System.IntPtr]::Zero, $lp) | Out-Null
Start-Sleep -Milliseconds $WaitMs
# final tiny jiggle-less hover keep
[TT]::PostMessageW($h, 0x0200, [System.IntPtr]::Zero, $lp) | Out-Null
Start-Sleep -Milliseconds 400
$found = @()
$cb = [TT+EnumProc]{
  param($hwnd, $l)
  $sb = New-Object System.Text.StringBuilder 256
  [TT]::GetClassNameW($hwnd, $sb, 256) | Out-Null
  if ($sb.ToString() -eq 'FluxPopupClass' -and [TT]::IsWindowVisible($hwnd)) {
    $r = New-Object TT+RECT
    [TT]::GetWindowRect($hwnd, [ref]$r) | Out-Null
    $script:found += "$hwnd vis at $($r.Left),$($r.Top) size $($r.Right-$r.Left)x$($r.Bottom-$r.Top)"
  }
  return $true
}
[TT]::EnumWindows($cb, [System.IntPtr]::Zero) | Out-Null
if ($found.Count -eq 0) { Write-Output "NO_POPUP" } else { $found | ForEach-Object { Write-Output "POPUP: $_" } }
