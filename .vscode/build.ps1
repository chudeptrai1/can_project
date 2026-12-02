$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$pluginsRoot = 'D:/Soft/ST/STM32CubeIDE_2.1.1/STM32CubeIDE/plugins'

function Find-Tool([string] $pattern) {
    $tool = Get-ChildItem -Path "$pluginsRoot/$pattern" -File | Select-Object -First 1
    if (-not $tool) { throw "STM32 tool missing: $pattern. Check pluginsRoot in .vscode/build.ps1." }
    return $tool.FullName
}

$makeExe = Find-Tool '*externaltools.make*/tools/bin/make.exe'
$gccExe = Find-Tool '*externaltools.gnu-tools*/tools/bin/arm-none-eabi-gcc.exe'
# Supply the toolchain even when VS Code was opened without a toolchain PATH.
$env:PATH = "$(Split-Path $gccExe);$(Split-Path $makeExe);$env:PATH"
if (-not (Test-Path "$projectRoot/Debug/makefile")) {
    throw 'Debug/makefile is missing. Build Debug once in STM32CubeIDE to generate it.'
}
& $makeExe -C "$projectRoot/Debug" -j4 all
exit $LASTEXITCODE
