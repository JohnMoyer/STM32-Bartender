$ErrorActionPreference = 'Stop'

. "$PSScriptRoot\set_sources.ps1"

Push-Location $PSScriptRoot
try {
    cmake --preset debug
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }

    cmake --build --preset debug
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}
finally {
    Pop-Location
}
