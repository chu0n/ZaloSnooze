#Requires -Version 7.0
param(
    [string]$Executable = (Join-Path (Split-Path $PSScriptRoot -Parent) 'build\ZaloSnooze.exe')
)
$ErrorActionPreference = 'Stop'
$version = [Diagnostics.FileVersionInfo]::GetVersionInfo($Executable).ProductVersion
$title = 'ZaloSnooze v' + $version
$temporary = Join-Path ([IO.Path]::GetTempPath()) ('ZaloSnooze-ui-' + [guid]::NewGuid().ToString('N'))
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using System.Text;
public static class SnoozeUi {
    private delegate bool Callback(IntPtr window, IntPtr data);
    [DllImport("user32.dll")] private static extern bool EnumWindows(Callback callback, IntPtr data);
    [DllImport("user32.dll")] private static extern uint GetWindowThreadProcessId(IntPtr window, out uint pid);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr window, StringBuilder text, int size);
    [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr window, int id);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr window);
    [DllImport("user32.dll")] public static extern bool IsWindowEnabled(IntPtr window);
    [DllImport("user32.dll")] public static extern IntPtr SendMessage(IntPtr window, uint message, IntPtr wp, IntPtr lp);
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr window, uint message, IntPtr wp, IntPtr lp);
    public static IntPtr Find(uint pid, string title) {
        IntPtr found = IntPtr.Zero;
        EnumWindows(delegate(IntPtr window, IntPtr data) {
            uint owner;
            GetWindowThreadProcessId(window, out owner);
            if (owner != pid) return true;
            var text = new StringBuilder(512);
            GetWindowText(window, text, text.Capacity);
            if (text.ToString() != title) return true;
            found = window;
            return false;
        }, IntPtr.Zero);
        return found;
    }
    public static string Text(IntPtr window) {
        var text = new StringBuilder(1024);
        GetWindowText(window, text, text.Capacity);
        return text.ToString();
    }
}
'@
function TextOf($window, $id) { [SnoozeUi]::Text([SnoozeUi]::GetDlgItem($window, $id)) }
$process = $null
try {
    New-Item -ItemType Directory -Path $temporary | Out-Null
    Copy-Item -LiteralPath $Executable -Destination $temporary
    $process = Start-Process -FilePath (Join-Path $temporary 'ZaloSnooze.exe') -ArgumentList '--settings' -PassThru
    $deadline = (Get-Date).AddSeconds(15)
    $window = [IntPtr]::Zero
    while ((Get-Date) -lt $deadline -and $window -eq [IntPtr]::Zero) {
        $window = [SnoozeUi]::Find([uint32]$process.Id, $title)
        if ($window -eq [IntPtr]::Zero) { Start-Sleep -Milliseconds 200 }
    }
    if ($window -eq [IntPtr]::Zero) { throw 'The settings window did not open.' }
    while ((Get-Date) -lt $deadline -and -not [SnoozeUi]::IsWindowVisible($window)) {
        Start-Sleep -Milliseconds 100
    }
    if (-not [SnoozeUi]::IsWindowVisible($window)) { throw 'The settings window stayed hidden.' }
    foreach ($id in 1001, 1002, 1008, 1101) {
        if (-not [SnoozeUi]::IsWindowVisible([SnoozeUi]::GetDlgItem($window, $id))) {
            throw "Control $id is not visible."
        }
    }
    if ([string]::IsNullOrWhiteSpace((TextOf $window 1002))) { throw 'The startup button has no label.' }
    if ([string]::IsNullOrWhiteSpace((TextOf $window 1008))) { throw 'The introduction text is empty.' }
    $meta = TextOf $window 1001
    if ($meta -notmatch '^(Portable|Installed)') { throw 'The installation line is missing.' }
    if ($meta.Length -lt 10 -or $meta -notmatch ':') { throw 'The startup status line is incomplete.' }
    $auto = [SnoozeUi]::GetDlgItem($window, 1118)
    $frequency = [SnoozeUi]::GetDlgItem($window, 1119)
    if (-not [SnoozeUi]::IsWindowVisible($auto) -or
        -not [SnoozeUi]::IsWindowVisible($frequency)) { throw 'The update controls are missing.' }
    if (-not [SnoozeUi]::IsWindowEnabled($frequency)) {
        throw 'The update frequency is disabled while checking is on.'
    }
    [void][SnoozeUi]::SendMessage($auto, 0x00F5, [IntPtr]::Zero, [IntPtr]::Zero)
    Start-Sleep -Milliseconds 400
    if ([SnoozeUi]::IsWindowEnabled($frequency)) {
        throw 'The update frequency stayed enabled after turning updates off.'
    }
    $ini = Join-Path $temporary 'ZaloSnooze.ini'
    if (-not (Test-Path -LiteralPath $ini)) { throw 'Turning updates off did not save settings.' }
    if ((Get-Content -LiteralPath $ini -Raw) -notmatch 'UpdateCheck=false') {
        throw 'The update setting was not saved.'
    }
    [void][SnoozeUi]::SendMessage($auto, 0x00F5, [IntPtr]::Zero, [IntPtr]::Zero)
    Start-Sleep -Milliseconds 400
    if (-not [SnoozeUi]::IsWindowEnabled($frequency)) {
        throw 'The update frequency stayed disabled after turning updates on.'
    }
    [void][SnoozeUi]::PostMessage($window, 0x10, [IntPtr]::Zero, [IntPtr]::Zero)
    if (-not $process.WaitForExit(10000)) { throw 'The settings window did not close.' }
    if ($process.ExitCode -ne 0) { throw "Unexpected exit code: $($process.ExitCode)" }
    Write-Output 'PASS: settings window, startup button, update controls, status line, clean exit'
} finally {
    if ($process -and -not $process.HasExited) { $process.Kill() }
    Remove-Item -LiteralPath $temporary -Recurse -Force -ErrorAction SilentlyContinue
}
