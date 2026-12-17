
$ErrorActionPreference = "Stop"

$root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path

$src = Join-Path $root "firmware\components\service\sensor_service.c"
$test = Join-Path $PSScriptRoot "test_sensor_service.c"
$exe = Join-Path $PSScriptRoot "test_sensor_service.exe"

$serviceInclude = Join-Path $root "firmware\components\service\include"
$halInclude = Join-Path $root "firmware\components\sensor_hal\include"

$gcc = "C:\msys64\ucrt64\bin\gcc.exe"

$env:Path = "C:\msys64\ucrt64\bin;C:\msys64\usr\bin;$env:Path"

if (-not (Test-Path $gcc)) {
    throw "GCC not found: $gcc"
}

& $gcc `
    -std=c11 `
    -Wall -Wextra -Werror `
    -I (Join-Path $PSScriptRoot "stubs") `
    -I $serviceInclude `
    -I $halInclude `
    $src `
    $test `
    -o $exe

if ($LASTEXITCODE -ne 0) {
    throw "Native compilation failed (exit code $LASTEXITCODE)"
}

& $exe

if ($LASTEXITCODE -ne 0) {
    throw "Native tests failed (exit code $LASTEXITCODE)"
}
