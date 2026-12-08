param([string]$Exe, [string]$Out, [int]$Wait = 5, [int]$W = 1280, [int]$H = 1100, [int]$Wheel = 0, [int]$WX = 1100, [int]$WY = 600)
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public class DpiFix { [DllImport("user32.dll")] public static extern bool SetProcessDpiAwarenessContext(System.IntPtr c); }
"@
[DpiFix]::SetProcessDpiAwarenessContext([System.IntPtr]::op_Subtraction([System.IntPtr]::Zero, 4)) | Out-Null
Add-Type @"
using System; using System.Runtime.InteropServices;
public class PW2 {
  [DllImport("user32.dll")] public static extern bool PrintWindow(System.IntPtr h, System.IntPtr hdc, uint flags);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(System.IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern uint GetDpiForWindow(System.IntPtr h);
  [DllImport("user32.dll")] public static extern bool MoveWindow(System.IntPtr h, int x, int y, int w, int hh, bool r);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(System.IntPtr h);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint f, uint dx, uint dy, uint d, System.IntPtr e);
  public struct RECT { public int L, T, R, B; }
}
"@
$p = Start-Process -FilePath $Exe -PassThru -WorkingDirectory (Split-Path $Exe)
Start-Sleep -Seconds $Wait
$p.Refresh()
$h = $p.MainWindowHandle
if ($h -eq 0) { Write-Output "no window"; exit 1 }
$dpi = [PW2]::GetDpiForWindow($h)
$scale = $dpi / 96.0
if ($scale -lt 1.0) { $scale = 1.0 }
[PW2]::MoveWindow($h, 0, 0, [int]($W*$scale), [int]($H*$scale), $true) | Out-Null
Start-Sleep -Milliseconds 600
if ($Wheel -ne 0) {
  [PW2]::SetForegroundWindow($h) | Out-Null
  Start-Sleep -Milliseconds 400
  [PW2]::SetCursorPos([int]($WX*$scale), [int]($WY*$scale)) | Out-Null
  Start-Sleep -Milliseconds 200
  foreach ($i in 1..([math]::Abs($Wheel))) { [PW2]::mouse_event(0x800, 0, 0, [uint32]([int](-120 * [math]::Sign($Wheel))), [System.IntPtr]::Zero); Start-Sleep -Milliseconds 120 }
  Start-Sleep -Milliseconds 700
}
$r = New-Object PW2+RECT
[PW2]::GetWindowRect($h, [ref]$r) | Out-Null
$w = $r.R - $r.L; $hh = $r.B - $r.T
$bmp = New-Object System.Drawing.Bitmap $w, $hh
$g = [System.Drawing.Graphics]::FromImage($bmp)
$hdc = $g.GetHdc()
$ok = [PW2]::PrintWindow($h, $hdc, 2)
$g.ReleaseHdc($hdc)
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()
Write-Output "pw=$ok saved $Out ${w}x${hh}"
try { $p.Kill() } catch {}
