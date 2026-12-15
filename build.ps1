param(
    [string]$Zig = 'zig',
    [string]$Image = ''
)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force -Path 'build','dist' | Out-Null
    $common = @('cc','-target','x86_64-windows-gnu','-U_WIN32_WINNT','-D_WIN32_WINNT=0x0A00','-mcx16','-O2','-Wall','-Wextra','-Werror','-s')
    foreach ($pair in @(@('titulky','TitulkyCZ'), @('rozhrani','RozhraniCZ'))) {
        $src = 'src/' + $pair[0] + '.c'
        $out = 'dist/' + $pair[1] + '.dll'
        & $Zig @common -shared $src -lbcrypt -o $out
        if ($LASTEXITCODE -ne 0) { throw "Build failed for $src" }
    }
    if ($Image) {
        if (-not (Test-Path -LiteralPath $Image -PathType Leaf)) { throw "Missing $Image" }
        foreach ($kind in 'ui','sub') {
            $test = 'build/test_' + $kind + '.exe'
            & $Zig @common -UNDEBUG "src/test_$kind.c" -lbcrypt -o $test
            if ($LASTEXITCODE -ne 0) { throw "Build failed for $test" }
            & (Join-Path $PWD $test) $Image
            if ($LASTEXITCODE -ne 0) { throw "Tests failed for $test" }
        }
    }
} finally { Pop-Location }
