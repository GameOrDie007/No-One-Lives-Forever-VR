# Keeps one process's top windows far off the desktop until it exits, so a desk
# run never shows on his monitor (house rule 8 Dec 2026: hidden runs are off
# the desktop, and silent). Started hidden by look-shot.ps1 -OffDesk.
param([Parameter(Mandatory)] [int] $ProcessId, [int] $X = -6000, [int] $Y = 0, [int] $MaxSeconds = 600)
Add-Type -Name OffD -Namespace W -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int cx, int cy, uint flags);
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr l);
[DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
[DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
public delegate bool EnumProc(IntPtr h, IntPtr l);
public struct RECT { public int Left, Top, Right, Bottom; }
'@
$t0 = Get-Date
while (((Get-Date) - $t0).TotalSeconds -lt $MaxSeconds) {
    if (-not (Get-Process -Id $ProcessId -ErrorAction SilentlyContinue)) { break }
    $cb = [W.OffD+EnumProc]{ param($h, $l)
        $wp = [uint32]0; [void][W.OffD]::GetWindowThreadProcessId($h, [ref]$wp)
        if ($wp -eq $ProcessId -and [W.OffD]::IsWindowVisible($h)) {
            $r = New-Object W.OffD+RECT; [void][W.OffD]::GetWindowRect($h, [ref]$r)
            if ($r.Left -ne $X -or $r.Top -ne $Y) {
                # SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE
                [void][W.OffD]::SetWindowPos($h, [IntPtr]::Zero, $X, $Y, 0, 0, 0x0015)
            }
        }
        return $true }
    [void][W.OffD]::EnumWindows($cb, [IntPtr]::Zero)
    Start-Sleep -Milliseconds 50
}
