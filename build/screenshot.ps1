param([string]$Exe, [string]$Out, [string]$Prefix = "")
# Starts MicroSIP on the CI runner and captures its windows (theme check only).
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public static class W {
  public delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc f, IntPtr l);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int n);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint f);
  [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr h, int id);
  [DllImport("user32.dll")] public static extern IntPtr SendMessage(IntPtr h, uint m, IntPtr w, ref RECT l);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern void keybd_event(byte k, byte s, uint f, IntPtr e);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint f, uint x, uint y, uint d, IntPtr e);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
  [StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  public static List<IntPtr> Windows(uint pid) {
    var list = new List<IntPtr>();
    EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p); if (p == pid) list.Add(h); return true; }, IntPtr.Zero);
    return list;
  }
  public static string Cls(IntPtr h) { var s = new StringBuilder(256); GetClassName(h, s, 256); return s.ToString(); }
  public static string Txt(IntPtr h) { var s = new StringBuilder(256); GetWindowText(h, s, 256); return s.ToString(); }
}
"@
New-Item -ItemType Directory -Force $Out | Out-Null

function ShotWindow($h, $name) {
  $r = New-Object W+RECT
  [W]::GetWindowRect($h, [ref]$r) | Out-Null
  $w = $r.R - $r.L; $hh = $r.B - $r.T
  Write-Host "shot $name h=$h rect=$($r.L),$($r.T),$($r.R),$($r.B)"
  if ($w -le 0 -or $hh -le 0) { return }
  $bmp = New-Object System.Drawing.Bitmap $w, $hh
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $hdc = $g.GetHdc()
  [W]::PrintWindow($h, $hdc, 2) | Out-Null   # PW_RENDERFULLCONTENT
  $g.ReleaseHdc($hdc)
  $bmp.Save((Join-Path $Out "$Prefix$name.png"), [System.Drawing.Imaging.ImageFormat]::Png)
  $g.Dispose(); $bmp.Dispose()
}

function NextTab() {
  # Ctrl+Tab (MicroSIP switches tabs with it); real keyboard input
  [W]::keybd_event(0x11, 0, 0, [IntPtr]::Zero)
  [W]::keybd_event(0x09, 0, 0, [IntPtr]::Zero)
  [W]::keybd_event(0x09, 0, 2, [IntPtr]::Zero)
  [W]::keybd_event(0x11, 0, 2, [IntPtr]::Zero)
}

$p = Start-Process $Exe -PassThru
Start-Sleep 10
$i = 0
foreach ($h in [W]::Windows($p.Id)) {
  $c = [W]::Cls($h); $t = [W]::Txt($h); $v = [W]::IsWindowVisible($h)
  Write-Host "window $h class=$c title=$t visible=$v"
  if ($v) { $i++; ShotWindow $h ("win{0}-{1}" -f $i, $c) }
}
$main = [IntPtr]::Zero
foreach ($h in [W]::Windows($p.Id)) { if ([W]::Cls($h) -eq "MicroSIP") { $main = $h; break } }
Write-Host "main=$main"
function Alive($tag) { $p.Refresh(); Write-Host "[$tag] alive=$(-not $p.HasExited) main=$main visible=$([W]::IsWindowVisible($main))" }
Alive "found"
# close visible dialogs other than the main window (e.g. account dialog on first run)
foreach ($h in [W]::Windows($p.Id)) {
  if ($h -ne $main -and [W]::IsWindowVisible($h) -and [W]::Cls($h) -eq "#32770") { [W]::PostMessage($h, 0x0010, [IntPtr]0, [IntPtr]0) | Out-Null }
}
Start-Sleep 1
Alive "after-close-dialogs"
if ($main -ne [IntPtr]::Zero) {
  [W]::ShowWindow($main, 9) | Out-Null
  Alive "after-show"
  [W]::SetForegroundWindow($main) | Out-Null
  Start-Sleep 2
  Alive "after-foreground"
  $tab = [W]::GetDlgItem($main, 1000)
  Write-Host "tab=$tab"
  for ($t = 0; $t -lt 3; $t++) {
    Write-Host "click tab $t"
    if ($t -gt 0) { [W]::SetForegroundWindow($main) | Out-Null; NextTab }
    Start-Sleep 2
    Alive "after-click-$t"
    try { ShotWindow $main ("main-tab{0}" -f $t) } catch { Write-Host "Shot failed: $_" }
  }
}
Get-WinEvent -FilterHashtable @{LogName='Application'; StartTime=(Get-Date).AddMinutes(-5)} -ErrorAction SilentlyContinue |
  Where-Object { $_.Message -match 'MicroSIP' } | Select-Object -First 3 | ForEach-Object { Write-Host "EVENT $($_.Id): $($_.Message)" }
Stop-Process $p -Force -ErrorAction SilentlyContinue
Get-ChildItem $Out | Select-Object Name, Length
