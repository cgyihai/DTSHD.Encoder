Add-Type @"
using System;
using System.Runtime.InteropServices;
public class SW {
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(System.IntPtr h, System.IntPtr after, int x, int y, int w, int hh, uint flags);
  [DllImport("user32.dll")] public static extern bool MoveWindow(System.IntPtr h, int x, int y, int w, int hh, bool r);
}
"@
$p = Get-Process -Name 'DTS-HD_Encoder' -ErrorAction SilentlyContinue
if (-not $p) { Write-Output "not running"; exit 1 }
$h = $p.MainWindowHandle
[SW]::SetWindowPos($h, [System.IntPtr]::op_Subtraction([System.IntPtr]::Zero,1), 0,0,0,0, 3) | Out-Null
foreach ($ly in 57, 117, 200) {
  for ($lx = 100; $lx -le 1200; $lx += 25) {
    $sx = [int](7 + $lx * 1.75); $sy = [int]($ly * 1.75)
    [SW]::SetCursorPos($sx, $sy) | Out-Null
    Start-Sleep -Milliseconds 60
  }
}
[SW]::SetWindowPos($h, [System.IntPtr]::op_Subtraction([System.IntPtr]::Zero,2), 0,0,0,0, 3) | Out-Null
Write-Output "sweep done"
