param([string]$BinaryPath)
$ErrorActionPreference = 'Stop'
if (-not $BinaryPath) {
    $BinaryPath = Join-Path $PSScriptRoot 'bin\pcc.exe'
    if (-not (Test-Path -LiteralPath $BinaryPath)) {
        $BinaryPath = Join-Path $PSScriptRoot '..\build\pcc.exe'
    }
}
$BinaryPath = (Resolve-Path -LiteralPath $BinaryPath).Path
$installBin = Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'Programs\pcc\bin'
New-Item -ItemType Directory -Force -Path $installBin | Out-Null
Copy-Item -LiteralPath $BinaryPath -Destination (Join-Path $installBin 'pcc.exe') -Force
$userPath = [Environment]::GetEnvironmentVariable('Path', 'User')
$entries = @($userPath -split ';' | Where-Object { $_ })
if ($entries.TrimEnd('\') -notcontains $installBin.TrimEnd('\')) {
    [Environment]::SetEnvironmentVariable('Path', (($entries + $installBin) -join ';'), 'User')
}
if (($env:Path -split ';').TrimEnd('\') -notcontains $installBin.TrimEnd('\')) {
    $env:Path = $installBin + ';' + $env:Path
}
# Notify Explorer so new terminals inherit the updated user PATH.
Add-Type -TypeDefinition 'using System; using System.Runtime.InteropServices; public static class PccEnvironment { [DllImport("user32.dll", CharSet = CharSet.Unicode, SetLastError = true)] public static extern IntPtr SendMessageTimeout(IntPtr window, uint message, UIntPtr wparam, string lparam, uint flags, uint timeout, out UIntPtr result); }'
[UIntPtr]$notificationResult = [UIntPtr]::Zero
[PccEnvironment]::SendMessageTimeout([IntPtr]0xffff, 0x1a, [UIntPtr]::Zero, 'Environment', 2, 5000, [ref]$notificationResult) | Out-Null
& (Join-Path $installBin 'pcc.exe') --version
Write-Output "Installed to $installBin and added to user PATH. Open a new terminal."
