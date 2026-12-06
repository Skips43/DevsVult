# Runs the automated combat tests with no window, then prints the results.
# Usage (in PowerShell, inside the unreal folder):
#   .\run_tests.ps1
# If Unreal is installed somewhere else, pass its folder:
#   .\run_tests.ps1 -Engine "D:\Epic Games\UE_5.8"
# Close the Unreal Editor first, and build the project at least once (see README).
param([string]$Engine = "C:\Program Files\Epic Games\UE_5.8")

$Editor = Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
if (-not (Test-Path $Editor)) {
    Write-Host "Can't find $Editor. Pass your Unreal folder with -Engine." -ForegroundColor Red
    exit 1
}
$Project = Join-Path $PSScriptRoot "DeusVult.uproject"

& $Editor $Project -ExecCmds="Automation RunTests DeusVult; Quit" -unattended -nullrhi -nosplash -nosound -stdout -FullStdOutLogOutput |
    Select-String -Pattern "Test Completed|Result=|TEST COMPLETE|Error:" |
    ForEach-Object { $_.Line }
exit $LASTEXITCODE
