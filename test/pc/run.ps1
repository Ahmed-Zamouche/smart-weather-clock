# Builds and runs the host-side clock settings and language tests on Windows.
$ErrorActionPreference = "Stop"

$Root = (Resolve-Path "$PSScriptRoot\..\..").Path
$OutDir = Join-Path $Root ".pio\build\sim"
$OutExe = Join-Path $OutDir "test_clock.exe"
$ArduinoJsonInc = Join-Path $Root ".pio\libdeps\smartclock\ArduinoJson\src"

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$VcVars = @(
    "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
) | Where-Object { Test-Path $_ } | Select-Object -First 1

if (-not $VcVars) {
    throw "Could not find vcvars64.bat."
}

$Cmd = "`"$VcVars`" >nul && clang++ -std=c++17 -O1 -D_CRT_SECURE_NO_WARNINGS " +
       "-I`"$Root\test\pc`" -I`"$Root\include`" -I`"$ArduinoJsonInc`" " +
       "`"$Root\test\pc\test_clock.cpp`" `"$Root\src\settings_model.cpp`" `"$Root\src\i18n.cpp`" -o `"$OutExe`""

cmd.exe /c $Cmd
if ($LASTEXITCODE -ne 0) {
    throw "test_clock build failed with exit code $LASTEXITCODE"
}

& $OutExe
if ($LASTEXITCODE -ne 0) {
    throw "test_clock failed with exit code $LASTEXITCODE"
}
