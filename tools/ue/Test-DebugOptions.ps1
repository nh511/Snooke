param(
    [Parameter(Mandatory=$true)][string]$EngineRoot,
    [Parameter(Mandatory=$true)][string]$CoreBinary,
    [Parameter(Mandatory=$true)][string]$Evidence,
    [ValidateSet('Development','DebugGame')][string]$Configuration = 'Development',
    [ValidateSet('Debug','Release')][string]$CoreConfiguration = 'Release',
    [switch]$Render,
    [ValidateRange(30,1800)][int]$TimeoutSeconds = 600
)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$project = Join-Path $root 'UnrealProject/Snooker.uproject'
$editor = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
if ($Configuration -eq 'DebugGame') {
    $editor = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Win64-DebugGame-Cmd.exe'
}
$version = Get-Content -LiteralPath (Join-Path $EngineRoot 'Engine/Build/Build.version') -Encoding UTF8 | ConvertFrom-Json
if ($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 8 -or $version.PatchVersion -ne 4) {
    throw 'FND-008 requires the actual UE 5.8.4 installation'
}
if (Test-Path -LiteralPath $Evidence) { throw 'Use a new evidence directory' }
New-Item -ItemType Directory -Path $Evidence -Force | Out-Null
$Evidence = (Resolve-Path -LiteralPath $Evidence).Path
function Invoke-Core([string]$Name, [string[]]$Arguments) {
    $program = Join-Path $CoreBinary "$CoreConfiguration/$Name.exe"
    $previous = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'
        & $program @Arguments 2>&1 | Set-Content -LiteralPath (Join-Path $Evidence "$Name.txt") -Encoding UTF8
        $code = $LASTEXITCODE
    }
    finally { $ErrorActionPreference = $previous }
    Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value "$Name=$code"
    if ($code -ne 0) { throw "$Name failed with exit $code" }
}
try {
    # Generate real physics diagnostics with this source's standalone executables.
    $bundle = Join-Path $root 'data/bundles/six-pocket-engineering.bundle'
    $lab = Join-Path $Evidence 'lab'
    $export = Join-Path $Evidence 'export'
    Invoke-Core 'snooker_physics_lab' @($bundle, $lab, 'ball-collision')
    Invoke-Core 'snooker_simulate' @($bundle, (Join-Path $lab 'ball-collision/initial.snapshot'),
        (Join-Path $lab 'ball-collision/shot.input'), $export, '--debug=all')
    $log = Join-Path $Evidence 'editor.log'
    $report = Join-Path $Evidence 'report'
    $arguments = @($project, '-Unattended', '-NoSound', '-NoSplash', '-Culture=en', '-NoLogTimes',
        '-DDC=Cold', "-AbsLog=$log", "-ReportExportPath=$report", '--debug=trajectory,physics-steps',
        '-SnookerDebugExpectedStartupMask=17', "-SnookerDebugExportDir=$export",
        '-ExecCmds=Automation RunTests Snooker.Foundation.,Automation Quit')
    if ($Render) { $arguments += "-SnookerDebugRenderEvidence=$(Join-Path $Evidence 'render')" }
    else { $arguments += '-NullRHI' }
    @{ Program=$editor; Arguments=$arguments; EngineVersion=$version; Configuration=$Configuration;
       Render=[bool]$Render; CoreBinary=$CoreBinary; CoreConfiguration=$CoreConfiguration } |
        ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $Evidence 'command.json') -Encoding UTF8
    $quoted = ($arguments | ForEach-Object { '"' + $_.Replace('"', '\"') + '"' }) -join ' '
    $process = Start-Process -FilePath $editor -ArgumentList $quoted -WindowStyle Hidden -PassThru `
        -RedirectStandardOutput (Join-Path $Evidence 'stdout.txt') `
        -RedirectStandardError (Join-Path $Evidence 'stderr.txt')
    $null = $process.Handle
    $deadline = [DateTime]::UtcNow.AddSeconds($TimeoutSeconds)
    while (-not $process.WaitForExit(1000)) {
        if ([DateTime]::UtcNow -gt $deadline) {
            $process.Kill()
            $process.WaitForExit()
            Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value 'Editor=TIMEOUT'
            throw "Editor exceeded $TimeoutSeconds seconds"
        }
    }
    $process.WaitForExit()
    $process.Refresh()
    $code = $process.ExitCode
    Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value "Editor=$code"
    if ($null -eq $code -or $code -ne 0) { throw "Editor exit code: $code" }
    $result = Get-Content -LiteralPath (Join-Path $report 'index.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    $expected = @('Snooker.Foundation.FND007.ModuleLoading', 'Snooker.Foundation.FND007.BasicUnits',
        'Snooker.Foundation.FND008.ConfigAndCommandLine', 'Snooker.Foundation.FND008.RuntimeMapping',
        'Snooker.Foundation.FND008.WorldDrawing', 'Snooker.Foundation.FND008.ExportedDiagnostics',
        'Snooker.Foundation.FND008.RenderedDiagnostics')
    if (@($result.tests).Count -ne $expected.Count -or $result.failed -ne 0 -or
        $result.notRun -ne 0 -or ($result.succeeded + $result.succeededWithWarnings) -ne $expected.Count) {
        throw 'Automation report has missing, failed or unexpected tests'
    }
    foreach ($name in $expected) {
        $test = @($result.tests | Where-Object { $_.fullTestPath -eq $name })
        if ($test.Count -ne 1 -or $test[0].state -ne 'Success') { throw "$name did not succeed exactly once" }
        "$name PASS; Editor exit=$code" | Add-Content -LiteralPath (Join-Path $Evidence 'summary.txt')
    }
    if (-not (Select-String -LiteralPath $log -SimpleMatch '**** TEST COMPLETE. EXIT CODE: 0 ****')) {
        throw 'Automation completion marker missing'
    }
    if ($Render) {
        $captures = @(Get-ChildItem -LiteralPath (Join-Path $Evidence 'render') -Filter '*.png')
        if ($captures.Count -ne 8 -or @($captures | Where-Object { $_.Length -eq 0 }).Count) {
            throw 'Real RHI run must produce eight nonempty none/single-category/all/final-none captures'
        }
        $measurements = Get-Item -LiteralPath (Join-Path $Evidence 'render/pixel-counts.txt')
        if ($measurements.Length -eq 0) { throw 'Real RHI pixel measurements are empty' }
    }
    $debugGameLoaded = Select-String -LiteralPath $log -SimpleMatch 'UnrealEditor-SnookerPhysicsUE-Win64-DebugGame.dll'
    if ($Configuration -eq 'DebugGame' -and -not $debugGameLoaded) {
        throw 'Automation did not load this DebugGame plugin binary'
    }
    Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value 'Driver=0'
    Get-Content -LiteralPath (Join-Path $Evidence 'summary.txt') -Encoding UTF8
}
catch {
    $_ | Out-String | Set-Content -LiteralPath (Join-Path $Evidence 'driver-error.txt') -Encoding UTF8
    Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value 'Driver=1'
    throw
}
