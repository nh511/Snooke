param(
    [Parameter(Mandatory=$true)][string]$EngineRoot,
    [Parameter(Mandatory=$true)][string]$Evidence,
    [ValidateSet('FND007', 'COR007', 'COR008', 'COR009')][string]$Suite = 'FND007',
    [ValidateSet('Development', 'DebugGame')][string]$Configuration = 'Development',
    [ValidateRange(30,1800)][int]$TimeoutSeconds = 300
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
    throw 'Snooker Automation requires the actual UE 5.8.4 installation'
}
$filter = 'Snooker.Foundation.FND007.'
$expected = @('Snooker.Foundation.FND007.ModuleLoading', 'Snooker.Foundation.FND007.BasicUnits')
if ($Suite -eq 'COR007') {
    $filter = 'Snooker.Integration.COR007.'
    $expected = @('Snooker.Integration.COR007.SubsystemLifecycle',
        'Snooker.Integration.COR007.ComponentLifecycle', 'Snooker.Integration.COR007.UnavailableService')
}
if ($Suite -eq 'COR008') {
    $filter = 'Snooker.Integration.COR008.'
    $expected = @('Snooker.Integration.COR008.Vectors', 'Snooker.Integration.COR008.Quaternions',
        'Snooker.Integration.COR008.Transforms', 'Snooker.Integration.COR008.InvalidInputs')
}
if ($Suite -eq 'COR009') {
    $filter = 'Snooker.Integration.'
    $expected = @('Snooker.Integration.COR007.SubsystemLifecycle',
        'Snooker.Integration.COR007.ComponentLifecycle', 'Snooker.Integration.COR007.UnavailableService',
        'Snooker.Integration.COR008.Vectors', 'Snooker.Integration.COR008.Quaternions',
        'Snooker.Integration.COR008.Transforms', 'Snooker.Integration.COR008.InvalidInputs',
        'Snooker.Integration.COR009.SharedSourceLinkage')
}
if (Test-Path -LiteralPath $Evidence) { throw 'Use a new evidence directory' }
New-Item -ItemType Directory -Path $Evidence -Force | Out-Null
$Evidence = (Resolve-Path -LiteralPath $Evidence).Path
try {
    $log = Join-Path $Evidence 'editor.log'
    $report = Join-Path $Evidence 'report'
    # Automation Quit is queued after the tests and propagates test failures to the process exit.
    # An immediate QUIT_EDITOR would race the asynchronous test queue.
    $arguments = @($project, '-Unattended', '-NullRHI', '-NoSound', '-NoSplash', '-Culture=en',
        '-NoLogTimes', '-DDC=Cold', "-AbsLog=$log", "-ReportExportPath=$report",
        "-ExecCmds=Automation RunTests $filter,Automation Quit")
    @{ Program=$editor; Arguments=$arguments; EngineVersion=$version; Suite=$Suite; Configuration=$Configuration } | ConvertTo-Json -Depth 4 |
        Set-Content -LiteralPath (Join-Path $Evidence 'command.json') -Encoding UTF8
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
    if ($Configuration -eq 'DebugGame' -and -not (Select-String -LiteralPath $log -SimpleMatch 'UnrealEditor-SnookerPhysicsUE-Win64-DebugGame.dll')) {
        throw 'Automation did not load the actual DebugGame plugin binary'
    }
    Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value 'Driver=0'
    Get-Content -LiteralPath (Join-Path $Evidence 'summary.txt') -Encoding UTF8
}
catch {
    $_ | Out-String | Set-Content -LiteralPath (Join-Path $Evidence 'driver-error.txt') -Encoding UTF8
    Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value 'Driver=1'
    throw
}
