param(
    [string]$EngineRoot = "C:\Program Files\Epic Games\UE_5.8"
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$UProject = Join-Path $ProjectRoot "AceOnlineNext.uproject"
$BuildBat = Join-Path $EngineRoot "Engine\Build\BatchFiles\Build.bat"
$EditorExe = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor.exe"

Write-Host "=== 1/3 Pulling latest AceOnlineNext changes from GitHub ===" -ForegroundColor Cyan
Push-Location $ProjectRoot
git pull
Pop-Location

Write-Host "=== 2/3 Compiling AceOnlineNextEditor (UE 5.8) ===" -ForegroundColor Cyan
& $BuildBat AceOnlineNextEditor Win64 Development -Project="$UProject" -WaitMutex -FromMsBuild
if ($LASTEXITCODE -ne 0) {
    throw "Build failed with exit code $LASTEXITCODE"
}

Write-Host "=== 3/3 Launching Unreal Engine 5.8 Editor ===" -ForegroundColor Green
Start-Process -FilePath $EditorExe -ArgumentList "`"$UProject`""
