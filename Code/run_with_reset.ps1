param(
    [string]$ElfPath,
    [string]$BuildDirectory = (Join-Path $PSScriptRoot 'build\Debug')
)

$ErrorActionPreference = 'Stop'

if (-not $ElfPath) {
    if (-not (Test-Path -LiteralPath $BuildDirectory -PathType Container)) {
        throw "Build directory '$BuildDirectory' does not exist. Build the project first with .\build_project.ps1."
    }

    $elfFiles = @(Get-ChildItem -LiteralPath $BuildDirectory -Filter '*.elf' -File)
    if ($elfFiles.Count -eq 0) {
        throw "No ELF file found in '$BuildDirectory'. Build the project first with .\build_project.ps1."
    }
    if ($elfFiles.Count -gt 1) {
        throw "Multiple ELF files found in '$BuildDirectory'. Select one with -ElfPath."
    }

    $ElfPath = $elfFiles[0].FullName
}

if (-not (Test-Path -LiteralPath $ElfPath -PathType Leaf)) {
    throw "ELF file '$ElfPath' does not exist."
}

$ElfPath = (Resolve-Path -LiteralPath $ElfPath).Path
& STM32_Programmer_CLI.exe -c port=SWD -w $ElfPath -v -rst
if ($LASTEXITCODE -ne 0) {
    throw "STM32 programmer failed with exit code $LASTEXITCODE."
}
