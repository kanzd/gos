# Build GOS from Windows using WSL (Windows Subsystem for Linux) with Debian 13.
#   Right-click > Run with PowerShell, or:  powershell -ExecutionPolicy Bypass -File build-windows.ps1
$ErrorActionPreference = 'Stop'
$distros = (wsl.exe -l -q 2>$null) -replace "`0", '' | Where-Object { $_ -match '\S' }
if (-not ($distros -contains 'Debian')) {
    Write-Host "Debian for WSL is not installed. Installing it now (may need a restart)..." -ForegroundColor Yellow
    wsl.exe --install -d Debian
    Write-Host "When Debian has finished setting up, run this script again." -ForegroundColor Yellow
    exit 0
}
$src = (wsl.exe -d Debian wslpath -a ($PSScriptRoot -replace '\', '/')).Trim()
Write-Host "Building GOS in WSL from $src" -ForegroundColor Cyan
wsl.exe -d Debian -u root -- bash -c "cd '$src' && ./build.sh"
