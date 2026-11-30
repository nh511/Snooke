param(
    [Parameter(Mandatory=$true)][string]$BuildDirectory,
    [Parameter(Mandatory=$true)][string]$CTest,
    [Parameter(Mandatory=$true)][string]$Evidence
)
$ErrorActionPreference = 'Stop'
$BuildDirectory = (Resolve-Path -LiteralPath $BuildDirectory).Path
if (Test-Path -LiteralPath $Evidence) { throw 'Use a new evidence directory' }
New-Item -ItemType Directory -Path $Evidence -Force | Out-Null
$Evidence = (Resolve-Path -LiteralPath $Evidence).Path
try {
    foreach ($configuration in 'Debug','Release') {
        $exe = Join-Path $BuildDirectory "$configuration/snooker_test_units.exe"
        if (-not (Test-Path -LiteralPath $exe)) { throw "Build $configuration first" }
        @{ Program=$exe; Arguments=@('--expect-centimeters','99') } | ConvertTo-Json |
            Set-Content -LiteralPath (Join-Path $Evidence "$configuration-command.json") -Encoding UTF8
        $previous = $ErrorActionPreference
        $ErrorActionPreference = 'Continue'
        & $exe --expect-centimeters 99 > (Join-Path $Evidence "$configuration-raw.txt") 2>&1
        $code = $LASTEXITCODE
        $ErrorActionPreference = $previous
        Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value "$configuration-raw=$code"
        if ($code -ne 1) { throw "Expected numeric assertion exit 1, got $code" }
        if (-not (Select-String -LiteralPath (Join-Path $Evidence "$configuration-raw.txt") -SimpleMatch 'FAIL expected centimeters mismatch')) {
            throw 'Expected numeric assertion diagnostic missing'
        }
        # Separate temporary CTest registration; deliberately no WILL_FAIL inversion.
        $probe = Join-Path $Evidence $configuration
        New-Item -ItemType Directory -Path $probe | Out-Null
        $testDefinition = 'add_test(IntentionalUnitsMismatch [==[' + $exe.Replace('\','/') + ']==] --expect-centimeters 99)'
        Set-Content -LiteralPath (Join-Path $probe 'CTestTestfile.cmake') -Value $testDefinition -Encoding UTF8
        $arguments = @('--test-dir', $probe, '--output-on-failure', '--no-tests=error')
        @{ Program=$CTest; Arguments=$arguments } | ConvertTo-Json |
            Set-Content -LiteralPath (Join-Path $Evidence "$configuration-ctest-command.json") -Encoding UTF8
        $ErrorActionPreference = 'Continue'
        & $CTest @arguments > (Join-Path $Evidence "$configuration-ctest.txt") 2>&1
        $code = $LASTEXITCODE
        $ErrorActionPreference = $previous
        Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value "$configuration-ctest=$code"
        if ($code -ne 8) { throw "Expected CTest test-failure exit 8, got $code" }
        if (-not (Select-String -LiteralPath (Join-Path $Evidence "$configuration-ctest.txt") -SimpleMatch 'FAIL expected centimeters mismatch')) {
            throw 'CTest did not capture the numeric assertion failure'
        }
        Write-Output "$configuration PASS failure propagation: raw=1, CTest=8"
    }
    Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value 'Driver=0'
}
catch {
    $_ | Out-String | Set-Content -LiteralPath (Join-Path $Evidence 'driver-error.txt') -Encoding UTF8
    Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value 'Driver=1'
    throw
}
