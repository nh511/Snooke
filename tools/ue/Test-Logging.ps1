param(
    [Parameter(Mandatory=$true)][string]$EngineRoot,
    [Parameter(Mandatory=$true)][string]$Evidence
)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$project = Join-Path $root 'UnrealProject/Snooker.uproject'
$editor = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$version = Get-Content -LiteralPath (Join-Path $EngineRoot 'Engine/Build/Build.version') -Encoding UTF8 | ConvertFrom-Json
if ($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 8 -or $version.PatchVersion -ne 4) {
    throw 'FND-006 requires the actual UE 5.8.4 installation'
}
if (Test-Path -LiteralPath $Evidence) { throw 'Use a new evidence directory' }
New-Item -ItemType Directory -Path $Evidence -Force | Out-Null
$Evidence = (Resolve-Path -LiteralPath $Evidence).Path
$names = @('Physics', 'Rules', 'Shot', 'Replay', 'Validation', 'Interaction')
$cases = @(
    @{ Name='default'; Mode='default'; Native='Verbose' },
    @{ Name='trace'; Mode='trace'; Native='Verbose' },
    @{ Name='core-filter'; Mode='core-filter'; Native='Verbose' },
    @{ Name='native-filter'; Mode='trace'; Native='select' },
    @{ Name='native-level'; Mode='trace'; Native='Warning' },
    @{ Name='native-off'; Mode='trace'; Native='off' },
    @{ Name='production'; Mode='production'; Native='Verbose' }
)
foreach ($case in $cases) {
    $filters = foreach ($name in $names) {
        $verbosity = $case.Native
        if ($verbosity -eq 'select') {
            $verbosity = if ($name -eq 'Physics') { 'Warning' } elseif ($name -eq 'Shot') { 'Verbose' } else { 'off' }
        }
        "LogSnooker$name $verbosity"
    }
    $log = Join-Path $Evidence ($case.Name + '.log')
    $arguments = @($project, '-Unattended', '-NullRHI', '-NoSound', '-NoSplash', '-Culture=en',
        '-NoLogTimes', "-AbsLog=$log", "-LogCmds=$($filters -join ',')",
        "-ExecCmds=Snooker.Log.Probe $($case.Mode),QUIT_EDITOR")
    @{ Program=$editor; Arguments=$arguments } | ConvertTo-Json -Depth 3 |
        Set-Content -LiteralPath (Join-Path $Evidence ($case.Name + '-command.json')) -Encoding UTF8
    $quoted = ($arguments | ForEach-Object { '"' + $_.Replace('"', '\"') + '"' }) -join ' '
    $process = Start-Process -FilePath $editor -ArgumentList $quoted -WindowStyle Hidden -PassThru `
        -RedirectStandardOutput (Join-Path $Evidence ($case.Name + '-stdout.txt')) `
        -RedirectStandardError (Join-Path $Evidence ($case.Name + '-stderr.txt'))
    # Retain the handle: Windows PowerShell 5.1 can otherwise lose ExitCode after WaitForExit.
    $null = $process.Handle
    $finished = $false
    for ($wait = 0; $wait -lt 3 -and -not $finished; ++$wait) { $finished = $process.WaitForExit(60000) }
    if (-not $finished) {
        $process.Kill()
        Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value "$($case.Name)=TIMEOUT"
        throw "$($case.Name): Editor did not exit within 180 seconds"
    }
    $process.WaitForExit()
    $process.Refresh()
    $code = $process.ExitCode
    Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value "$($case.Name)=$code"
    if ($code -ne 0) { throw "$($case.Name): Editor exit $code" }
    $lines = @(Get-Content -LiteralPath $log -Encoding UTF8 | Where-Object {
        $_ -match 'LogSnooker\w+:.*\[shot=42\] FND006 probe level='
    })
    $expectedCount = 0
    foreach ($name in $names) {
        $levels = @(0,1,2,3)
        if ($case.Name -eq 'default') { $levels = @(1,2,3) }
        if ($case.Name -eq 'production' -or $case.Name -eq 'native-level') { $levels = @(2,3) }
        if ($case.Name -eq 'native-off') { $levels = @() }
        if ($case.Name -eq 'core-filter') {
            if ($name -eq 'Rules') { $levels = @() }
            if ($name -eq 'Physics') { $levels = @(2,3) }
        }
        if ($case.Name -eq 'native-filter') {
            $levels = if ($name -eq 'Physics') { @(2,3) } elseif ($name -eq 'Shot') { @(0,1,2,3) } else { @() }
        }
        foreach ($level in $levels) {
            $severity = @('Verbose: ', '', 'Warning: ', 'Error: ')[$level]
            $prefix = "LogSnooker${name}: $severity[shot=42] FND006 probe level=$level "
            $matches = @($lines | Where-Object { $_.Contains($prefix) })
            if ($matches.Count -ne 1) { throw "$($case.Name): expected exactly one $name level=$level" }
            $utf8 = 'UTF-8=' + [char]0x51fb + [char]0x7403 + ' 100%'
            if (-not $matches[0].Contains($utf8)) { throw "$($case.Name): UTF-8 or literal percent corrupted" }
            ++$expectedCount
        }
    }
    if ($lines.Count -ne $expectedCount) { throw "$($case.Name): unexpected records ($($lines.Count) vs $expectedCount)" }
    $result = "$($case.Name): PASS $expectedCount records; Editor exit=$code"
    Add-Content -LiteralPath (Join-Path $Evidence 'summary.txt') -Value $result
    Write-Output $result
}
