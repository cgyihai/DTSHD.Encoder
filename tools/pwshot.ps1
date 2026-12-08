param([string]$Exe, [string]$Out, [int]$Wait = 5, [int]$W = 1280, [int]$H = 1100)
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public class DpiFix { [DllImport("user32.dll")] public static extern bool SetProcessDpiAwarenessContext(System.IntPtr c); }
"@
[DpiFix]::SetProcessDpiAwarenessContext([System.IntPtr]::op_Subtraction([System.IntPtr]::Zero, 4)) | Out-Null
Add-Type @"
using System; using System.Runtime.InteropServices;
public class PW {
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint flags);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h, int x, int y, int w, int hh, bool r);
  public struct RECT { public int L, T, R, B; }
}
"@
$p = Start-Process -FilePath $Exe -PassThru -WorkingDirectory (Split-Path $Exe)
Start-Sleep -Seconds $Wait
$p.Refresh()
$h = $p.MainWindowHandle
if ($h -eq 0) { Write-Output "no window"; exit 1 }
$dpi = [PW]::GetDpiForWindow($h)
$scale = $dpi / 96.0
if ($scale -lt 1.0) { $scale = 1.0 }
[PW]::MoveWindow($h, 0, 0, [int]($W*$scale), [int]($H*$scale), $true) | Out-Null
Start-Sleep -Milliseconds 800
$r = New-Object PW+RECT
[PW]::GetWindowRect($h, [ref]$r) | Out-Null
$w = $r.R - $r.L; $hh = $r.B - $r.T
$bmp = New-Object System.Drawing.Bitmap $w, $hh
$g = [System.Drawing.Graphics]::FromImage($bmp)
$hdc = $g.GetHdc()
$ok = [PW]::PrintWindow($h, $hdc, 2)
$g.ReleaseHdc($hdc)
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()
Write-Output "pw=$ok saved $Out ${w}x${hh}"
try { $p.Kill() } catch {}
