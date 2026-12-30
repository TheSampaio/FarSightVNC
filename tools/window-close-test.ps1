<#
.SYNOPSIS
  Regression test: closing the last window ends the viewer process.

.DESCRIPTION
  Starts the viewer built in this repository (never an installed one) in
  several situations and closes its windows with window messages only:
  Home alone (WM_CLOSE and SC_CLOSE, which the X button, Alt+F4 and the
  taskbar send), one session, two sessions, a session from the command line,
  and the last session tab closed with the middle button (it must turn into
  Home, then the Home tab closes the window). The process must exit, with no
  window left. Fake servers run on 127.0.0.1:5931-5933 only
  (tools/fake-farsight-server.py, TightVNC mode).

  The viewer saves the history of the test connections, so
  HKCU\Software\TightVNC\Viewer and HKCU\Software\FarSightVNC\Viewer are
  exported first and restored at the end, and the export is compared byte
  for byte. Added for FarSightVNC on 2026-12-30 (v1.14: the window did not
  close since v1.13).

.EXAMPLE
  .\tools\window-close-test.ps1
#>
param(
  [string]$Exe = (Join-Path $PSScriptRoot '..\build\bin\x64\Release\fsvncviewer.exe'),
  [string]$Python = 'python'
)
$ErrorActionPreference = 'Stop'
$Exe = (Resolve-Path $Exe).Path
$server = Join-Path $PSScriptRoot 'fake-farsight-server.py'
$work = Join-Path ([IO.Path]::GetTempPath()) ("fsv-close-test-" + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory $work | Out-Null

Add-Type -TypeDefinition @'
using System; using System.Collections.Generic; using System.Runtime.InteropServices; using System.Text;
public static class CloseTestWin {
  public delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc f, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumChildWindows(IntPtr p, EnumProc f, IntPtr l);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetParent(IntPtr h);
  [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr h);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern IntPtr PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr SendMessage(IntPtr h, uint m, IntPtr w, string l);
  public static string Cls(IntPtr h) { var s = new StringBuilder(256); GetClassName(h, s, 256); return s.ToString(); }
  public static List<IntPtr> Shells(uint pid) {
    var list = new List<IntPtr>();
    EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p);
      if (p == pid && IsWindowVisible(h) && Cls(h) == "TvnWindowClass") list.Add(h); return true; }, IntPtr.Zero);
    return list;
  }
  public static List<IntPtr> Children(IntPtr parent, string cls) {
    var list = new List<IntPtr>();
    EnumChildWindows(parent, (h, l) => { if (GetParent(h) == parent && Cls(h) == cls) list.Add(h); return true; }, IntPtr.Zero);
    return list;
  }
}
'@

$keys = @(@('HKCU\Software\TightVNC\Viewer', 'tight'), @('HKCU\Software\FarSightVNC\Viewer', 'fsv'))
$present = @{}
foreach ($k in $keys) {
  $present[$k[1]] = Test-Path ('Registry::' + $k[0])
  if ($present[$k[1]]) { cmd /c "reg export `"$($k[0])`" `"$(Join-Path $work "$($k[1]).reg")`" /y 2>nul" | Out-Null }
}
$servers = @()
$failures = 0
function Wait-Shell([System.Diagnostics.Process]$p) {
  for ($i = 0; $i -lt 60; $i++) {
    $s = @([CloseTestWin]::Shells([uint32]$p.Id))
    if ($s.Count -gt 0) { return $s[0] }
    Start-Sleep -Milliseconds 250
  }
  throw 'the viewer window did not appear'
}
function Connect([IntPtr]$shell, [string]$address) {
  $page = @([CloseTestWin]::Children($shell, 'FsvHomePage') | Where-Object { [CloseTestWin]::IsWindowVisible($_) })[0]
  $edit = @([CloseTestWin]::Children($page, 'Edit'))[0]
  [void][CloseTestWin]::SendMessage($edit, 0x000C, [IntPtr]::Zero, $address)
  [void][CloseTestWin]::PostMessage($edit, 0x0100, [IntPtr]0x0D, [IntPtr]0x001C0001)
  Start-Sleep 3
}
function Point([IntPtr]$shell, [int]$x) {
  $k = [CloseTestWin]::GetDpiForWindow($shell) / 96.0
  return [IntPtr](([int](20 * $k) -shl 16) -bor ([int]($x * $k) -band 0xFFFF))
}
# The title bar: "+" after count tabs, the middle button on tab index.
function New-Tab([IntPtr]$shell, [int]$count) {
  $lp = Point $shell (8 + $count * 244 + 14)
  [void][CloseTestWin]::PostMessage($shell, 0x0201, [IntPtr]1, $lp)
  [void][CloseTestWin]::PostMessage($shell, 0x0202, [IntPtr]0, $lp)
  Start-Sleep 1
}
function Middle-Close([IntPtr]$shell, [int]$index) {
  $lp = Point $shell (8 + $index * 244 + 60)
  [void][CloseTestWin]::PostMessage($shell, 0x0200, [IntPtr]0, $lp)
  [void][CloseTestWin]::PostMessage($shell, 0x0207, [IntPtr]0x10, $lp)
  [void][CloseTestWin]::PostMessage($shell, 0x0208, [IntPtr]0, $lp)
  Start-Sleep 2
}
function Check([string]$name, [System.Diagnostics.Process]$p, [bool]$expectExit) {
  $exited = $p.WaitForExit(8000)
  $ok = $exited -eq $expectExit
  "{0,-48} {1}" -f $name, $(if ($ok) { 'ok' } else { "FAILED (exited=$exited)" })
  if (-not $ok) { $script:failures++ }
}
function Start-Viewer([string[]]$arguments = @()) {
  $p = if ($arguments.Count -gt 0) { Start-Process $Exe -ArgumentList $arguments -PassThru } else { Start-Process $Exe -PassThru }
  $shell = Wait-Shell $p
  Start-Sleep 2
  return @($p, $shell)
}
try {
  foreach ($port in 5931, 5932, 5933) {
    $servers += Start-Process $Python -ArgumentList @('-I', $server, '--port', $port, '--mode', 'tightvnc', '--duration', '600') -WindowStyle Hidden -PassThru
  }
  Start-Sleep 1
  $p, $s = Start-Viewer
  [void][CloseTestWin]::PostMessage($s, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero)
  Check 'Home alone, WM_CLOSE' $p $true
  $p, $s = Start-Viewer
  [void][CloseTestWin]::PostMessage($s, 0x0112, [IntPtr]0xF060, [IntPtr]::Zero)
  Check 'Home alone, SC_CLOSE (X, Alt+F4, taskbar)' $p $true
  $p, $s = Start-Viewer
  Connect $s '127.0.0.1::5931'
  [void][CloseTestWin]::PostMessage($s, 0x0112, [IntPtr]0xF060, [IntPtr]::Zero)
  Check 'one session, SC_CLOSE' $p $true
  $p, $s = Start-Viewer
  Connect $s '127.0.0.1::5931'
  New-Tab $s 1
  Connect $s '127.0.0.1::5932'
  [void][CloseTestWin]::PostMessage($s, 0x0112, [IntPtr]0xF060, [IntPtr]::Zero)
  Check 'two sessions, SC_CLOSE' $p $true
  $p, $s = Start-Viewer @('127.0.0.1::5933')
  Start-Sleep 2
  [void][CloseTestWin]::PostMessage($s, 0x0112, [IntPtr]0xF060, [IntPtr]::Zero)
  Check 'command line session, SC_CLOSE' $p $true
  $p, $s = Start-Viewer
  Connect $s '127.0.0.1::5931'
  Middle-Close $s 0
  $homes = @([CloseTestWin]::Children($s, 'FsvHomePage')).Count
  $alive = -not $p.HasExited
  "{0,-48} {1}" -f 'last session tab closed: Home, still running', $(if ($alive -and $homes -eq 1) { 'ok' } else { "FAILED (alive=$alive homes=$homes)" })
  if (-not ($alive -and $homes -eq 1)) { $failures++ }
  Middle-Close $s 0
  Check 'last Home tab closed: the process exits' $p $true
} finally {
  Get-Process fsvncviewer -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $Exe } |
    ForEach-Object { Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue }
  foreach ($srv in $servers) { Stop-Process -Id $srv.Id -Force -ErrorAction SilentlyContinue }
  Start-Sleep -Milliseconds 500
  # reg.exe reports success on stderr: not an error here.
  $ErrorActionPreference = 'Continue'
  $restored = $true
  foreach ($k in $keys) {
    $path = 'Registry::' + $k[0]
    if (Test-Path $path) { Remove-Item $path -Recurse -Force }
    if ($present[$k[1]]) {
      $backup = Join-Path $work "$($k[1]).reg"
      $check = Join-Path $work "$($k[1]).check.reg"
      cmd /c "reg import `"$backup`" 2>nul" | Out-Null
      cmd /c "reg export `"$($k[0])`" `"$check`" /y 2>nul" | Out-Null
      if ((Get-FileHash $backup).Hash -ne (Get-FileHash $check).Hash) { $restored = $false }
    }
  }
  "registry restored: $(if ($restored) { 'byte-identical' } else { 'MISMATCH, see ' + $work })"
  if ($restored) { Remove-Item $work -Recurse -Force }
}
if ($failures -gt 0) { "window-close-test: $failures failed"; exit 1 }
'window-close-test: all checks passed'
