param([switch]$Test)
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force -Path build | Out-Null
    gcc -std=c11 -O2 -Wall -Wextra -Werror -DMAKE_ICON goz.c -o build/icon.exe
    if ($LASTEXITCODE) {throw 'Icon build failed'}
    .\build\icon.exe
    if ($LASTEXITCODE) {throw 'Icon generation failed'}
    windres -I build eye.rc build/eye.o
    if ($LASTEXITCODE) {throw 'Resource build failed'}
    gcc -std=c11 -Os -Wall -Wextra -Werror -s -municode -mwindows -static -finput-charset=UTF-8 '-Wl,--no-insert-timestamp' goz.c build/eye.o -o build/GozKirp.exe -lgdi32 -luser32 -lshell32
    if ($LASTEXITCODE) {throw 'Build failed'}
    if ($Test) {
        $p=Start-Process -FilePath '.\build\GozKirp.exe' -ArgumentList '--test' -Wait -PassThru -WindowStyle Hidden
        if ($p.ExitCode) {throw "Self-test failed ($($p.ExitCode))"}
        Write-Output 'Tests OK'
    }
    Get-FileHash -Algorithm SHA256 .\build\GozKirp.exe
} finally {Pop-Location}
