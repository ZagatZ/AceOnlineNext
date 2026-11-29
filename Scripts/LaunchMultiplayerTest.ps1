param(
    [string]$EngineRoot = "C:\Program Files\Epic Games\UE_5.8",
    [string]$MapName = "MapaTest",
    [int]$ClientCount = 2
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$UProject = Join-Path $ProjectRoot "AceOnlineNext.uproject"
$EditorExe = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor.exe"

Write-Host "=== Starting Local Headless Server ($MapName) with Iris Replication ===" -ForegroundColor Cyan
Start-Process -FilePath $EditorExe -ArgumentList "`"$UProject`" $MapName -server -log -nosteam -port=7777"

Start-Sleep -Seconds 5

for ($i = 1; $i -le $ClientCount; $i++) {
    $PosX = 40 + ($i - 1) * 900
    Write-Host "=== Launching Client #$i connecting to 127.0.0.1:7777 ===" -ForegroundColor Green
    Start-Process -FilePath $EditorExe -ArgumentList "`"$UProject`" 127.0.0.1:7777 -game -windowed -ResX=960 -ResY=540 -WinX=$PosX -WinY=80"
}
