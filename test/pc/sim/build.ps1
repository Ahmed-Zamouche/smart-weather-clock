# Builds the SmartClock host simulator into .pio/build/sim/smartclock-sim.exe (Windows MSVC / clang++).
$ErrorActionPreference = "Stop"

$Root = (Resolve-Path "$PSScriptRoot\..\..\..").Path
$OutDir = Join-Path $Root ".pio\build\sim"
$OutExe = Join-Path $OutDir "smartclock-sim.exe"
$ArduinoJsonInc = Join-Path $Root ".pio\libdeps\smartclock\ArduinoJson\src"

if (-not (Test-Path $ArduinoJsonInc)) {
    throw "ArduinoJson not found at $ArduinoJsonInc. Run 'pio run -e smartclock' once first."
}

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

# Locate vcvars64.bat from Visual Studio Build Tools
$VcVars = @(
    "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
) | Where-Object { Test-Path $_ } | Select-Object -First 1

if (-not $VcVars) {
    throw "Could not find vcvars64.bat. Install Visual Studio Build Tools (C++)."
}

# Read FW_VERSION from platformio.ini
$FwVersion = "1.0.0"
$PioIni = Get-Content (Join-Path $Root "platformio.ini") -Raw
if ($PioIni -match '-DFW_VERSION=\\"([^\\]+)\\"') {
    $FwVersion = $Matches[1]
}

$Sources = @(
    "$Root\test\pc\sim\sim_main.cpp",
    "$Root\test\pc\sim\sim_runtime.cpp",
    "$Root\src\lcd.cpp",
    "$Root\src\fonts_gen.cpp",
    "$Root\src\i18n.cpp",
    "$Root\src\settings_model.cpp",
    "$Root\src\settings.cpp",
    "$Root\src\ui.cpp",
    "$Root\src\media.cpp",
    "$Root\src\weather.cpp",
    "$Root\src\web_pages.cpp",
    "$Root\src\web.cpp"
)

$SrcArgs = ($Sources | ForEach-Object { "`"$_`"" }) -join " "
$Cmd = "`"$VcVars`" >nul && clang++ -std=c++17 -O2 -D_CRT_SECURE_NO_WARNINGS -DFW_VERSION=\`"$FwVersion\`" " +
       "-I`"$Root\test\pc\sim\shims`" -I`"$Root\test\pc\sim`" -I`"$Root\include`" -I`"$ArduinoJsonInc`" " +
       "$SrcArgs -lws2_32 -o `"$OutExe`""

cmd.exe /c $Cmd
if ($LASTEXITCODE -ne 0) {
    throw "Simulator build failed with exit code $LASTEXITCODE"
}

Write-Host "Built: $OutExe"
Write-Host ""
Write-Host "Run (TCP video + Web UI):"
Write-Host "  $OutExe --no-auth"
Write-Host "  ffplay -f rawvideo -pixel_format rgb565be -video_size 240x240 -framerate 10 -vf scale=480:480:flags=neighbor tcp://127.0.0.1:9000"
Write-Host "  Open http://127.0.0.1:8080/ in your browser"
