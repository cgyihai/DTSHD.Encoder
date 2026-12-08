Add-Type @"
using System;
using System.Runtime.InteropServices;
using System.Text;
public class T2 {
  [DllImport("user32.dll")] public static extern bool GetWindowRect(System.IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(System.IntPtr h, ref POINT p);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(System.IntPtr h, System.IntPtr after, int x, int y, int w, int hh, uint flags);
  [DllImport("user32.dll")] public static extern bool MoveWindow(System.IntPtr h, int x, int y, int w, int hh, bool r);
  [DllImport("user32.dll")] public static extern bool ShowWindow(System.IntPtr h, int c);
  [DllImport("user32.dll")] public static extern uint SendInput(uint n, INPUT[] inp, int cb);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, System.IntPtr l);
  [DllImport("user32.dll")] public static extern int GetClassNameW(System.IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(System.IntPtr h);
  public delegate bool EnumProc(System.IntPtr h, System.IntPtr l);
  public struct RECT { public int Left, Top, Right, Bottom; }
  public struct POINT { public int X, Y; }
  [StructLayout(LayoutKind.Sequential)] public struct INPUT { public uint type; public MOUSEINPUT mi; }
  [StructLayout(LayoutKind.Sequential)] public struct MOUSEINPUT { public int dx, dy; public uint mouseData, dwFlags, time; public System.IntPtr dwExtraInfo; }
}
"@
$p = Get-Process -Name 'DTS-HD_Encoder' -ErrorAction SilentlyContinue
if (-not $p) { Write-Output "not running"; exit 1 }
$h = $p.MainWindowHandle
# normalize position: restore + move to 0,0 + topmost
[T2]::ShowWindow($h, 9) | Out-Null
Start-Sleep -Milliseconds 300
[T2]::MoveWindow($h, 0, 0, 2210, 1250, $true) | Out-Null
[T2]::SetWindowPos($h, [System.IntPtr]::op_Subtraction([System.IntPtr]::Zero,1), 0,0,0,0, 3) | Out-Null
Start-Sleep -Milliseconds 600
$pt = New-Object T2+POINT
$pt.X = 0; $pt.Y = 0
[T2]::ClientToScreen($h, [ref]$pt) | Out-Null
Write-Output "client origin screen: $($pt.X),$($pt.Y)"
# target: logical (250,117) * 1.75 = (437,205) client px
$tx = $pt.X + 437; $ty = $pt.Y + 205
Write-Output "target screen: $tx,$ty"
# SendInput absolute move: normalize to 0-65535
$nx = [int]($tx * 65535 / 3439); $ny = [int]($ty * 65535 / 1439)
$inp = New-Object T2+INPUT
$inp.type = 0
$inp.mi.dx = $nx; $inp.mi.dy = $ny
$inp.mi.dwFlags = 0x8000 -bor 0x0001  # ABSOLUTE|MOVE
[T2]::SendInput(1, @($inp), [Runtime.InteropServices.Marshal]::SizeOf([type]([T2+INPUT]))) | Out-Null
Start-Sleep -Milliseconds 1600
$script:found = @()
$cb = [T2+EnumProc]{
  param($hwnd, $l)
  $sb = New-Object System.Text.StringBuilder 256
  [T2]::GetClassNameW($hwnd, $sb, 256) | Out-Null
  if ($sb.ToString() -eq 'FluxPopupClass' -and [T2]::IsWindowVisible($hwnd)) {
    $r = New-Object T2+RECT
    [T2]::GetWindowRect($hwnd, [ref]$r) | Out-Null
    $script:found += "at $($r.Left),$($r.Top) size $($r.Right-$r.Left)x$($r.Bottom-$r.Top)"
  }
  return $true
}
[T2]::EnumWindows($cb, [System.IntPtr]::Zero) | Out-Null
if ($script:found.Count -eq 0) { Write-Output "NO_POPUP" } else { $script:found | ForEach-Object { Write-Output "POPUP $_" } }
# remove topmost
[T2]::SetWindowPos($h, [System.IntPtr]::op_Subtraction([System.IntPtr]::Zero,2), 0,0,0,0, 3) | Out-Null
