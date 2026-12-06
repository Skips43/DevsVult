# Builds the Rust code, then runs the automated combat tests with no window.
# Usage (in PowerShell, inside the deus-vult folder):
#   .\run_tests.ps1 -Godot "C:\Godot\Godot_v4.7-stable_win64_console.exe"
# Tip: use the "_console.exe" Godot file so you can see the results.
param([string]$Godot = "godot")

Push-Location "$PSScriptRoot\rust"
cargo build
$built = $LASTEXITCODE
Pop-Location
if ($built -ne 0) { Write-Host "Rust build failed, fix the errors above first." -ForegroundColor Red; exit 1 }

& $Godot --headless --path "$PSScriptRoot\godot" --import | Out-Null
& $Godot --headless --fixed-fps 60 --path "$PSScriptRoot\godot" -s res://tests/run_tests.gd
exit $LASTEXITCODE
