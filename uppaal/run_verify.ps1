param(
    [string]$Key = "",
    [int]$Lease = 336
)

$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$modelPath = Join-Path $scriptDir "cps_joint_node.xml"
$queryPath = Join-Path $scriptDir "cps_joint_node.q"
$outPath   = Join-Path $scriptDir "verify_output.txt"

function Find-Verifyta {
    $cmd = Get-Command verifyta.exe -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }

    $candidates = @(
        "$env:LOCALAPPDATA\Programs\uppaal-5.0.0\bin\verifyta.exe",
        "$env:LOCALAPPDATA\Programs\uppaal-5.0.0\uppaal-5.0.0-win64\bin\verifyta.exe"
    )
    foreach ($c in $candidates) {
        if (Test-Path $c) { return $c }
    }

    $found = Get-ChildItem "$env:LOCALAPPDATA\Programs" -Recurse -Filter "verifyta.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($found) { return $found.FullName }

    throw "verifyta.exe nao encontrado. Instale o UPPAAL 5.0 em $env:LOCALAPPDATA\Programs\uppaal-5.0.0 ou adicione-o ao PATH."
}

$verifyta = Find-Verifyta
Write-Host "Usando verifyta: $verifyta" -ForegroundColor Cyan

if ($Key -ne "") {
    Write-Host "Registrando chave de licenca (lease = $Lease h)..." -ForegroundColor Cyan
    & $verifyta --key $Key --lease $Lease
    if ($LASTEXITCODE -ne 0) {
        throw "Falha ao registrar a chave de licenca (codigo $LASTEXITCODE)."
    }
}

Write-Host "Executando verificacao formal..." -ForegroundColor Cyan
$output = & $verifyta -u $modelPath $queryPath 2>&1
$exitCode = $LASTEXITCODE

$output | Tee-Object -FilePath $outPath
if ($exitCode -ne 0) {
    Write-Warning "verifyta encerrou com codigo $exitCode. Se faltar licenca academica, registre em https://uppaal.veriaal.dk/academic.html e execute: .\uppaal\run_verify.ps1 -Key `"SUA_CHAVE`""
    exit $exitCode
}

Write-Host "`nRelatorio salvo em: $outPath" -ForegroundColor Green
