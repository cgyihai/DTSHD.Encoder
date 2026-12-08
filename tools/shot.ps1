param([string]$Exe, [string]$Out, [int]$Wait = 4, [string]$Keys = "", [switch]$KeepOpen, [int]$W = 1280, [int]$H = 800, [string]$Env = "")
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
Add-Type @"
using System; using System.Runtime.InteropServices;
public class W32 {
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int n);
  [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h, int x, int y, int w, int hh, bool r);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, System.IntPtr after, int x, int y, int w, int hh, uint flags);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint f, int dx, int dy, uint d, IntPtr e);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint f);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
}
"@
[W32]::SetProcessDPIAware() | Out-Null
$p = Start-Process -FilePath $Exe -PassThru -WorkingDirectory (Split-Path $Exe)
Start-Sleep -Seconds $Wait
$p.Refresh()
$h = $p.MainWindowHandle
if ($h -eq 0) { Write-Output "no window"; try { $p.Kill() } catch {}; exit 1 }
[W32]::ShowWindow($h, 9) | Out-Null
$dpi = 96.0
try { Add-Type -AssemblyName 'System.Drawing' -ErrorAction SilentlyContinue; $dpi = 96.0 } catch {}
# 按窗口 DPI 放大到 1280x800 逻辑尺寸
$sig = '[System.Runtime.InteropServices.DllImport("user32.dll")] public static extern uint GetDpiForWindow(System.IntPtr h);'
$t = Add-Type -MemberDefinition $sig -Name DpiUtil -Namespace W -PassThru -ErrorAction SilentlyContinue
if ($t) { $dpi = [W.DpiUtil]::GetDpiForWindow($h) }
$scale = $dpi / 96.0
$ww = [int]($W * $scale); $hh = [int]($H * $scale)
[W32]::MoveWindow($h, 0, 0, $ww, $hh, $true) | Out-Null
[W32]::SetForegroundWindow($h) | Out-Null
Start-Sleep -Milliseconds 1200
if ($Keys -ne "") {
  foreach ($step in $Keys.Split(";")) {
    if ($step.StartsWith("click:")) {
      $xy = $step.Substring(6).Split(","); $r = New-Object W32+RECT; [W32]::GetWindowRect($h, [ref]$r) | Out-Null
      [W32]::SetCursorPos($r.L + [int]$xy[0], $r.T + [int]$xy[1]) | Out-Null; Start-Sleep -Milliseconds 150
      [W32]::mouse_event(2,0,0,0,[IntPtr]::Zero); [W32]::mouse_event(4,0,0,0,[IntPtr]::Zero); Start-Sleep -Milliseconds 900
    } elseif ($step.StartsWith("wait:")) { Start-Sleep -Milliseconds ([int]$step.Substring(5)) }
    elseif ($step.StartsWith("wheel:")) {
      $xy = $step.Substring(6).Split(","); $r = New-Object W32+RECT; [W32]::GetWindowRect($h, [ref]$r) | Out-Null
      [W32]::SetCursorPos($r.L + [int]$xy[0], $r.T + [int]$xy[1]) | Out-Null; Start-Sleep -Milliseconds 100
      [W32]::mouse_event(0x800,0,0,[uint32]([int]$xy[2]),[IntPtr]::Zero); Start-Sleep -Milliseconds 700
    }
    else { [System.Windows.Forms.SendKeys]::SendWait($step); Start-Sleep -Milliseconds 700 }
  }
}
[W32]::SetWindowPos($h, [System.IntPtr]::new(-1), 0, 0, 0, 0, 3) | Out-Null
[W32]::SetForegroundWindow($h) | Out-Null
Start-Sleep -Milliseconds 400
$r = New-Object W32+RECT
[W32]::GetWindowRect($h, [ref]$r) | Out-Null
$w = $r.R - $r.L; $hh = $r.B - $r.T
$bmp = New-Object System.Drawing.Bitmap $w, $hh
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen($r.L, $r.T, 0, 0, (New-Object System.Drawing.Size $w, $hh))
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()
Write-Output "saved $Out ${w}x${hh}"
if (-not $KeepOpen) { try { $p.Kill() } catch {} }
