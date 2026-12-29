param([string]$Compiler = "ISCC.exe")
$ErrorActionPreference = "Stop"
Push-Location "$PSScriptRoot\.."
try {
    New-Item -ItemType Directory -Force dist | Out-Null
    Copy-Item Source\SnakeGrove.exe dist\SnakeGrove.exe
    (Get-FileHash dist\SnakeGrove.exe -Algorithm SHA256).Hash |
        Set-Content dist\SnakeGrove.sha256 -Encoding ascii
    & $Compiler /Q installer\SnakeGrove.iss
    if ($LASTEXITCODE) { throw "Offline installer build failed" }
    & $Compiler /Q /DOnline installer\SnakeGrove.iss
    if ($LASTEXITCODE) { throw "Online installer build failed" }
} finally {
    Pop-Location
}
