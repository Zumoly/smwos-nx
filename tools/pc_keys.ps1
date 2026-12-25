# smwos-nx: posts key presses to renut.exe's window (no focus needed) on a schedule, for PC test runs that must pass
# menus. -Plan "40:13,50:13,60:32,..." = seconds since start : virtual key (13 Enter = Start, 32 Space = A, 40 Down).
param([string]$Plan, [int]$Repeat = 0)
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class K { [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l); }
"@
$t0 = Get-Date
$steps = $Plan.Split(',') | ForEach-Object { $a = $_.Split(':'); @{ t = [double]$a[0]; vk = [int]$a[1] } }
foreach ($s in $steps) {
  while (((Get-Date) - $t0).TotalSeconds -lt $s.t) { Start-Sleep -Milliseconds 200 }
  $p = Get-Process renut -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowHandle -ne 0 } | Select-Object -First 1
  if (-not $p) { Write-Output "no window at $($s.t)"; continue }
  [K]::PostMessage($p.MainWindowHandle, 0x100, [IntPtr]$s.vk, [IntPtr]1) | Out-Null
  Start-Sleep -Milliseconds 150
  [K]::PostMessage($p.MainWindowHandle, 0x101, [IntPtr]$s.vk, [IntPtr]0xC0000001) | Out-Null
  Write-Output "key $($s.vk) at $($s.t)"
}
