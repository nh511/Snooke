param(
    [Parameter(Mandatory=$true)][string]$ProjectDirectory,
    [Parameter(Mandatory=$true)][string]$DumpBin,
    [Parameter(Mandatory=$true)][string]$Evidence
)
$ErrorActionPreference = 'Stop'
if (Test-Path -LiteralPath $Evidence) { throw 'Use a new evidence directory' }
New-Item -ItemType Directory -Path $Evidence -Force | Out-Null
try {
    $binary = Join-Path $ProjectDirectory 'Binaries/Win64/Snooker-Win64-Shipping.exe'
    $bytes = [IO.File]::ReadAllBytes($binary)
    $ascii = [Text.Encoding]::ASCII.GetString($bytes)
    $wide = [Text.Encoding]::Unicode.GetString($bytes)
    foreach ($marker in @('Snooker.Debug.', 'Physics step:', 'Loaded read-only core diagnostics:')) {
        if ($ascii.Contains($marker) -or $wide.Contains($marker)) { throw "Shipping contains diagnostic marker: $marker" }
    }
    $engineDirectory = Join-Path $ProjectDirectory 'Intermediate/Build/Win64/x64/Snooker/Shipping/Engine'
    $definitions = @(Get-ChildItem -LiteralPath $engineDirectory -Filter 'SharedDefinitions*.h')
    if (-not $definitions.Count) { throw 'Shipping engine definitions missing' }
    if (-not ($definitions | Select-String -Pattern '^#define UE_BUILD_SHIPPING 1$')) {
        throw 'UE_BUILD_SHIPPING=1 not found in actual generated definitions'
    }
    $objects = @()
    foreach ($base in @($ProjectDirectory, (Join-Path $ProjectDirectory 'Plugins/SnookerPhysics'))) {
        foreach ($target in @('Snooker','UnrealGame')) {
            $directory = Join-Path $base "Intermediate/Build/Win64/x64/$target/Shipping/SnookerPhysicsUE"
            if (Test-Path -LiteralPath $directory) { $objects += Get-ChildItem -LiteralPath $directory -Filter '*.obj' }
        }
    }
    if (-not $objects.Count) { throw 'No actual Shipping plugin objects found' }
    $symbolLog = Join-Path $Evidence 'plugin-symbols.txt'
    foreach ($object in $objects) {
        $previous = $ErrorActionPreference
        try {
            $ErrorActionPreference = 'Continue'
            & $DumpBin /symbols $object.FullName 2>&1 | Add-Content -LiteralPath $symbolLog -Encoding UTF8
            $code = $LASTEXITCODE
        }
        finally { $ErrorActionPreference = $previous }
        if ($code -ne 0) { throw "dumpbin failed for $($object.Name): $code" }
    }
    # Inspect plugin objects, since the engine itself legitimately contains debug drawing symbols.
    $forbidden = Select-String -LiteralPath $symbolLog -Pattern 'UNDEF.*(ULineBatchComponent|UTextRenderComponent|USceneCaptureComponent2D|RegisterConsoleCommand|RegisterConsoleVariable)'
    if ($forbidden) { throw "Shipping plugin references diagnostics: $($forbidden[0].Line)" }
    @{ Binary=$binary; SHA256=(Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash;
       Definitions=@($definitions.FullName); PluginObjects=@($objects.FullName);
       DiagnosticMarkersFound=0; DiagnosticSymbolsFound=0; ExitCode=0 } |
        ConvertTo-Json -Depth 3 | Set-Content -LiteralPath (Join-Path $Evidence 'result.json') -Encoding UTF8
    'PASS Shipping definitions, executable markers and plugin object symbols'
}
catch {
    $_ | Out-String | Set-Content -LiteralPath (Join-Path $Evidence 'error.txt') -Encoding UTF8
    throw
}
