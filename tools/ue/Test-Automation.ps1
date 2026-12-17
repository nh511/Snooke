param(
    [Parameter(Mandatory=$true)][string]$EngineRoot,
    [Parameter(Mandatory=$true)][string]$Evidence,
    [ValidateSet('FND007', 'COR007', 'COR008', 'COR009', 'COR010', 'DAT001', 'DAT002', 'DAT003', 'DAT004', 'DAT005', 'DAT006', 'VAL001', 'VAL002', 'INT001', 'INT002', 'INT003', 'INT004', 'INT005', 'INT006', 'INT007', 'INT008', 'INT009', 'INT010', 'INT011', 'INT012', 'INT013', 'INT014', 'INT015', 'INT016', 'PRE001', 'PRE002')][string]$Suite = 'FND007',
    [string]$CoreBinary,
    [ValidateSet('Debug', 'Release')][string]$CoreConfiguration = 'Release',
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
if ($Suite -eq 'COR009' -or $Suite -eq 'COR010') {
    $filter = 'Snooker.Integration.COR007.+Snooker.Integration.COR008.+Snooker.Integration.COR009.'
    $expected = @('Snooker.Integration.COR007.SubsystemLifecycle',
        'Snooker.Integration.COR007.ComponentLifecycle', 'Snooker.Integration.COR007.UnavailableService',
        'Snooker.Integration.COR008.Vectors', 'Snooker.Integration.COR008.Quaternions',
        'Snooker.Integration.COR008.Transforms', 'Snooker.Integration.COR008.InvalidInputs',
        'Snooker.Integration.COR009.SharedSourceLinkage')
}
if ($Suite -eq 'COR010') {
    $filter += '+Snooker.Integration.COR010.'
    $expected += @('Snooker.Integration.COR010.SingleBall', 'Snooker.Integration.COR010.MultiBall',
        'Snooker.Integration.COR010.PocketPot', 'Snooker.Integration.COR010.Timeout',
        'Snooker.Integration.COR010.BoundaryContract')
}
if ($Suite -eq 'DAT001') {
    $filter = 'Snooker.Data.BallDefinition.'
    $expected = @('Snooker.Data.BallDefinition.AssetRoundTrip', 'Snooker.Data.BallDefinition.InvalidInputs')
}
if ($Suite -eq 'DAT002') {
    $filter = 'Snooker.Data.TableDefinition.'
    $expected = @('Snooker.Data.TableDefinition.AssetRoundTrip', 'Snooker.Data.TableDefinition.InvalidInputs')
}
if ($Suite -eq 'DAT003') {
    $filter = 'Snooker.Data.ClothProfile.'
    $expected = @('Snooker.Data.ClothProfile.AssetRoundTrip', 'Snooker.Data.ClothProfile.InvalidInputs')
}
if ($Suite -eq 'DAT004') {
    $filter = 'Snooker.Data.CushionProfile.'
    $expected = @('Snooker.Data.CushionProfile.AssetRoundTrip', 'Snooker.Data.CushionProfile.InvalidInputs')
}
if ($Suite -eq 'DAT005') {
    $filter = 'Snooker.Data.PocketProfile.'
    $expected = @('Snooker.Data.PocketProfile.AssetRoundTrip', 'Snooker.Data.PocketProfile.InvalidInputs')
}
if ($Suite -eq 'DAT006') {
    $filter = 'Snooker.Data.CueProfile.'
    $expected = @('Snooker.Data.CueProfile.AssetRoundTrip', 'Snooker.Data.CueProfile.InvalidInputs')
}
$labSuite = $Suite -in @('VAL001', 'VAL002')
if ($labSuite) {
    $filter = 'Snooker.Validation.PhysicsLab.'
    $expected = @('Snooker.Validation.PhysicsLab.MapPresets')
}
if ($Suite -eq 'VAL002') {
    $filter += '+Snooker.Validation.Trajectory.'
    $expected += 'Snooker.Validation.Trajectory.Views'
}
if ($Suite -in @('INT001', 'INT008', 'INT009', 'INT010', 'INT011', 'INT012', 'INT013', 'INT014', 'INT015', 'INT016')) {
    $filter = 'Snooker.Foundation.FND007.ModuleLoading+Snooker.Interaction.INT001.'
    $expected = @('Snooker.Foundation.FND007.ModuleLoading', 'Snooker.Interaction.INT001.TransitionMatrix',
        'Snooker.Interaction.INT001.CancelRecovery', 'Snooker.Interaction.INT001.Permissions')
    if ($Suite -in @('INT008', 'INT009', 'INT010', 'INT011', 'INT012', 'INT013', 'INT014', 'INT015', 'INT016')) {
        $filter += '+Snooker.Interaction.INT008.'
        $expected += @('Snooker.Interaction.INT008.Mouse', 'Snooker.Interaction.INT008.Gamepad')
    }
    if ($Suite -in @('INT009', 'INT010', 'INT011', 'INT012', 'INT013', 'INT014', 'INT015', 'INT016')) {
        $filter += '+Snooker.Interaction.INT009.'
        $expected += @('Snooker.Interaction.INT009.Mouse', 'Snooker.Interaction.INT009.Gamepad')
    }
    if ($Suite -in @('INT010', 'INT011', 'INT012', 'INT013', 'INT014', 'INT015', 'INT016')) {
        $filter += '+Snooker.Interaction.INT010.'
        $expected += 'Snooker.Interaction.INT010.StrikePoint'
    }
    if ($Suite -in @('INT011', 'INT012', 'INT013', 'INT014', 'INT015', 'INT016')) {
        $filter += '+Snooker.Interaction.INT011.'
        $expected += @('Snooker.Interaction.INT011.Profiles', 'Snooker.Interaction.INT011.Reach')
    }
    if ($Suite -in @('INT012', 'INT013', 'INT014', 'INT015', 'INT016')) {
        $filter += '+Snooker.Interaction.INT012.'
        $expected += @('Snooker.Interaction.INT012.Axis', 'Snooker.Interaction.INT012.Isolation')
    }
    if ($Suite -in @('INT013', 'INT014', 'INT015', 'INT016')) {
        $filter += '+Snooker.Interaction.INT013.'
        $expected += @('Snooker.Interaction.INT013.Mouse', 'Snooker.Interaction.INT013.Gamepad')
    }
    if ($Suite -in @('INT014', 'INT015', 'INT016')) {
        $filter += '+Snooker.Interaction.INT014.'
        $expected += @('Snooker.Interaction.INT014.Impulse', 'Snooker.Interaction.INT014.Sampling')
    }
    if ($Suite -in @('INT015', 'INT016')) {
        $filter += '+Snooker.Interaction.INT015.'
        $expected += @('Snooker.Interaction.INT015.Mouse', 'Snooker.Interaction.INT015.Gamepad',
            'Snooker.Interaction.INT015.Rejected')
    }
    if ($Suite -eq 'INT016') {
        $filter += '+Snooker.Interaction.INT016.'
        $expected += @('Snooker.Interaction.INT016.Settled', 'Snooker.Interaction.INT016.Rejected',
            'Snooker.Interaction.INT016.Fault', 'Snooker.Interaction.INT016.RulesRetry',
            'Snooker.Interaction.INT016.Replaced')
    }
}
if ($Suite -eq 'INT002') {
    $filter = 'Snooker.Foundation.FND007.ModuleLoading+Snooker.Interaction.INT002.'
    $expected = @('Snooker.Foundation.FND007.ModuleLoading', 'Snooker.Interaction.INT002.Assets')
    foreach ($action in 'Move','Look','Crouch','Approach','Aim','Spin','Pullback','Cancel') {
        $expected += "Snooker.Interaction.INT002.Keys.$action"
    }
}
if ($Suite -in @('INT003', 'INT004', 'INT005', 'INT006', 'INT007', 'PRE001', 'PRE002')) {
    $filter = 'Snooker.Foundation.FND007.ModuleLoading+Snooker.Interaction.INT003.'
    $expected = @('Snooker.Foundation.FND007.ModuleLoading', 'Snooker.Interaction.INT003.Circuit',
        'Snooker.Interaction.INT003.Blocking', 'Snooker.Interaction.INT003.Control')
    if ($Suite -in @('INT004', 'INT005', 'INT006', 'INT007', 'PRE001', 'PRE002')) {
        $filter += '+Snooker.Interaction.INT004.'
        $expected += @('Snooker.Interaction.INT004.Stance', 'Snooker.Interaction.INT004.Rail')
    }
    if ($Suite -in @('INT005', 'INT006', 'INT007', 'PRE001', 'PRE002')) {
        $filter += '+Snooker.Interaction.INT005.'
        $expected += @('Snooker.Interaction.INT005.Switch', 'Snooker.Interaction.INT005.Tracking')
    }
    if ($Suite -in @('PRE001', 'PRE002')) {
        $filter += '+Snooker.Presentation.PRE001.'
        $expected += @('Snooker.Presentation.PRE001.Framing', 'Snooker.Presentation.PRE001.Collision',
            'Snooker.Presentation.PRE001.Limits')
    }
    if ($Suite -in @('INT006', 'INT007', 'PRE002')) {
        $filter += '+Snooker.Interaction.INT006.'
        $expected += @('Snooker.Interaction.INT006.Line', 'Snooker.Interaction.INT006.Clearance')
    }
    if ($Suite -eq 'PRE002') {
        $filter += '+Snooker.Presentation.PRE002.'
        $expected += @('Snooker.Presentation.PRE002.Entry', 'Snooker.Presentation.PRE002.Orbit',
            'Snooker.Presentation.PRE002.Cancel')
    }
    if ($Suite -eq 'INT007') {
        $filter += '+Snooker.Interaction.INT007.'
        $expected += @('Snooker.Interaction.INT007.Reach', 'Snooker.Interaction.INT007.Obstacles')
    }
}
if (Test-Path -LiteralPath $Evidence) { throw 'Use a new evidence directory' }
New-Item -ItemType Directory -Path $Evidence -Force | Out-Null
$Evidence = (Resolve-Path -LiteralPath $Evidence).Path
function Invoke-ParityCommand([string]$Program, [string[]]$Arguments, [string]$Name, [int]$ExpectedCode = 0) {
    $previous = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'
        & $Program @Arguments 2>&1 | ForEach-Object { $_.ToString() } |
            Set-Content -LiteralPath (Join-Path $Evidence "$Name.txt") -Encoding UTF8
        $nativeCode = $LASTEXITCODE
    }
    finally { $ErrorActionPreference = $previous }
    Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value "$Name=$nativeCode (expected $ExpectedCode)"
    if ($nativeCode -ne $ExpectedCode) { throw "$Name returned $nativeCode; expected $ExpectedCode" }
}
try {
    if ($labSuite) {
        if (-not $CoreBinary) { throw "$Suite requires -CoreBinary for the standalone lab and simulation" }
        $lab = Join-Path $CoreBinary "$CoreConfiguration/snooker_physics_lab.exe"
        $simulation = Join-Path $CoreBinary "$CoreConfiguration/snooker_simulate.exe"
        $inputs = Join-Path $Evidence 'inputs'
        $bundle = Join-Path $root 'data/bundles/six-pocket-engineering.bundle'
        Invoke-ParityCommand $lab @($bundle, $inputs) 'cli-lab'
        Copy-Item -LiteralPath $bundle -Destination (Join-Path $inputs 'parameters.bundle')
        foreach ($scene in @('single-ball', 'ball-collision', 'cushion', 'pocket')) {
            $sceneDir = Join-Path $inputs $scene
            Invoke-ParityCommand $simulation @($bundle, (Join-Path $sceneDir 'initial.snapshot'),
                (Join-Path $sceneDir 'shot.input'), (Join-Path $sceneDir 'run')) "cli-$scene"
        }
    }
    if ($Suite -eq 'DAT002') {
        if (-not $CoreBinary) { throw 'DAT002 requires a fresh standalone -CoreBinary directory' }
        $tableCli = Join-Path $CoreBinary "$CoreConfiguration/snooker_table_definition.exe"
        if (-not (Test-Path -LiteralPath $tableCli -PathType Leaf)) { throw "Missing standalone table executable: $tableCli" }
        foreach ($folder in @('inputs', 'cli', 'ue', 'packages')) {
            New-Item -ItemType Directory -Path (Join-Path $Evidence $folder) | Out-Null
        }
        $tableNames = @('table-standard', 'table-training')
        foreach ($name in $tableNames) {
            $file = "$name.snooker"
            $inputFile = Join-Path $Evidence "inputs/$file"
            Copy-Item -LiteralPath (Join-Path $root "data/$file") -Destination $inputFile
            Invoke-ParityCommand $tableCli @($inputFile, (Join-Path $Evidence "cli/$file")) "cli-$name"
        }
    }
    if ($Suite -eq 'COR010') {
        if (-not $CoreBinary) { throw 'COR010 requires a fresh standalone -CoreBinary directory' }
        $parity = Join-Path $CoreBinary "$CoreConfiguration/snooker_parity.exe"
        if (-not (Test-Path -LiteralPath $parity -PathType Leaf)) { throw "Missing standalone parity executable: $parity" }
        $inputs = Join-Path $Evidence 'inputs'
        $outputs = Join-Path $Evidence 'ue'
        New-Item -ItemType Directory -Path $outputs | Out-Null
        $bundle = Join-Path $root 'data/bundles/six-pocket-engineering.bundle'
        Invoke-ParityCommand $parity @('prepare', $bundle, $inputs, 'all') 'cli-prepare'
    }
    $log = Join-Path $Evidence 'editor.log'
    $report = Join-Path $Evidence 'report'
    # Automation Quit is queued after the tests and propagates test failures to the process exit.
    # An immediate QUIT_EDITOR would race the asynchronous test queue.
    $arguments = @($project, '-Unattended', '-NullRHI', '-NoSound', '-NoSplash', '-Culture=en',
        '-NoLogTimes', '-DDC=Cold', "-AbsLog=$log", "-ReportExportPath=$report",
        "-ExecCmds=Automation RunTests $filter,Automation Quit")
    if ($Suite -in @('INT008', 'INT009', 'INT010', 'INT011', 'INT012', 'INT013', 'INT014', 'INT015', 'INT016', 'PRE001', 'PRE002')) {
        # The Editor Home panel polls the internet during PIE. Keep the offline
        # input suite independent of that request without filtering any warnings.
        $arguments += '-ini:Engine:[ConsoleVariables]:HomeScreen.EnableHomeScreen=0'
    }
    if ($Suite -eq 'COR010') {
        $arguments += @("-SnookerParityInputs=$inputs", "-SnookerParityOutput=$outputs")
    }
    if ($Suite -eq 'DAT002') {
        $arguments += "-SnookerTableEvidence=$Evidence"
    }
    if ($Suite -eq 'DAT003') {
        $arguments += "-SnookerClothEvidence=$Evidence"
    }
    if ($Suite -eq 'DAT004') {
        $arguments += "-SnookerCushionEvidence=$Evidence"
    }
    if ($Suite -eq 'DAT005') {
        $arguments += "-SnookerPocketEvidence=$Evidence"
    }
    if ($Suite -eq 'DAT006') {
        $arguments += "-SnookerCueEvidence=$Evidence"
    }
    if ($labSuite) {
        $arguments += "-SnookerLabReference=$inputs"
    }
    @{ Program=$editor; Arguments=$arguments; EngineVersion=$version; Suite=$Suite; Configuration=$Configuration;
       CoreBinary=$CoreBinary; CoreConfiguration=$CoreConfiguration } | ConvertTo-Json -Depth 4 |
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
    if ($Suite -in @('INT001', 'INT002', 'INT003', 'INT004', 'INT005', 'INT006', 'INT007', 'INT008', 'INT009', 'INT010', 'INT011', 'INT012', 'INT013', 'INT014', 'INT015', 'INT016', 'PRE001', 'PRE002')) {
        if ($result.succeededWithWarnings -ne 0 -or @($result.tests | Where-Object { $_.warnings -ne 0 }).Count) {
            throw "$Suite Automation must pass without warnings"
        }
        $gameDll = if ($Configuration -eq 'DebugGame') { 'UnrealEditor-SnookerGame-Win64-DebugGame.dll' } else { 'UnrealEditor-SnookerGame.dll' }
        $gameLoads = @(Select-String -LiteralPath $log -SimpleMatch -CaseSensitive "LogModuleManager: InternalLoadLibrary: 'SnookerGame' (")
        if ($gameLoads.Count -ne 1 -or -not $gameLoads[0].Line.EndsWith("/$gameDll')")) {
            throw "Expected SnookerGame to load from $gameDll"
        }
    }
    if ($Suite -eq 'INT001') {
        # Match whole native lines, including the last character. Other tests repeat valid edges.
        $states = @('FreeWalk', 'Observe', 'Approach', 'Aiming', 'SpinSelect', 'PracticeStroke',
            'CommitShot', 'Simulating', 'ShotReview')
        $forward = @('Observe', 'Approach', 'ConfirmStance', 'SelectSpin', 'BeginPractice',
            'ReleaseShot', 'ShotAccepted', 'BallsStopped', 'DismissReview')
        $expectedLogs = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
        for ($i = 0; $i -lt $states.Count; ++$i) {
            $from = $states[$i]
            foreach ($eventName in ($forward + @('Cancel', 'InvalidAction'))) {
                $to = $from
                if ($eventName -eq $forward[$i]) { $to = $states[($i + 1) % $states.Count] }
                if ($eventName -eq 'Cancel' -and $i -ge 1 -and $i -le 5) { $to = $states[$i - 1] }
                $outcome = if ($to -eq $from) { 'rejected' } else { 'accepted' }
                $null = $expectedLogs.Add("LogSnookerInteraction: [shot=41001] PlayerState $outcome from=$from event=$eventName to=$to")
            }
        }
        $lines = @(Select-String -LiteralPath $log -Encoding UTF8 -Pattern '^LogSnookerInteraction: .*PlayerState ')
        foreach ($line in $lines) {
            if (-not $expectedLogs.Contains($line.Line)) { throw "Invalid player transition at editor.log line $($line.LineNumber)" }
        }
        if (-not $expectedLogs.SetEquals([string[]]$lines.Line)) { throw 'Missing player transition logs' }
        "$gameDll loaded; $($expectedLogs.Count) state/event pairs verified in $($lines.Count) native logs" |
            Add-Content -LiteralPath (Join-Path $Evidence 'summary.txt')
    }
    if ($Suite -eq 'DAT002') {
        foreach ($name in $tableNames) {
            $cliFile = Join-Path $Evidence "cli/$name.snooker"
            $ueFile = Join-Path $Evidence "ue/$name.snooker"
            Invoke-ParityCommand (Join-Path $env:SystemRoot 'System32/fc.exe') @('/b', $cliFile, $ueFile) "compare-$name"
            $hash = (Get-FileHash -LiteralPath $ueFile -Algorithm SHA256).Hash
            "$name CLI/UE byte-for-byte PASS; SHA256=$hash" | Add-Content -LiteralPath (Join-Path $Evidence 'summary.txt')
        }
    }
    if ($Suite -eq 'COR010') {
        $comparator = Join-Path $root 'tools/parity/compare-parity.cjs'
        foreach ($scene in @('single-ball', 'multi-ball', 'pocket-pot', 'timeout')) {
            Invoke-ParityCommand 'node' @($comparator, (Join-Path $inputs "$scene/reference.json"),
                (Join-Path $outputs "$scene/ue.json")) "compare-$scene"
        }
        # Change the actual serialized ShotInput, rerun the independent core, and compare to UE.
        # Token 9 is ForwardSpeedMetersPerSecond in the existing 14-token unversioned format.
        $perturbed = Join-Path $Evidence 'perturbed-input'
        New-Item -ItemType Directory -Path $perturbed | Out-Null
        foreach ($name in @('parameters.bundle', 'initial.snapshot', 'shot.input')) {
            Copy-Item -LiteralPath (Join-Path $inputs "single-ball/$name") -Destination (Join-Path $perturbed $name)
        }
        $shotPath = Join-Path $perturbed 'shot.input'
        $shotTokens = (Get-Content -LiteralPath $shotPath -Raw -Encoding UTF8).Trim() -split '\s+'
        if ($shotTokens.Count -ne 14) { throw 'Unexpected ShotInput format for perturbation test' }
        $invariant = [Globalization.CultureInfo]::InvariantCulture
        $originalSpeed = [double]::Parse($shotTokens[9], $invariant)
        $shotTokens[9] = ($originalSpeed + 0.05).ToString('R', $invariant)
        [IO.File]::WriteAllText($shotPath, ($shotTokens -join ' '), (New-Object Text.UTF8Encoding($false)))
        $perturbedReference = Join-Path $perturbed 'reference.json'
        Invoke-ParityCommand $parity @('run', $perturbed, $perturbedReference) 'cli-perturbed-input'
        Invoke-ParityCommand 'node' @($comparator, $perturbedReference,
            (Join-Path $outputs 'single-ball/ue.json')) 'compare-perturbed-input' 1
        $differenceLine = @(Get-Content -LiteralPath (Join-Path $Evidence 'compare-perturbed-input.txt') -Encoding UTF8 |
            Where-Object { $_.StartsWith('DIFFERENCE ') })
        if ($differenceLine.Count -ne 1) { throw 'Perturbed input did not report exactly one first difference' }
        $differenceJson = $differenceLine[0].Substring('DIFFERENCE '.Length)
        $difference = $differenceJson | ConvertFrom-Json
        if ($difference.step -ne 0 -or $difference.ball -ne 1 -or $difference.field -ne 'input.forwardSpeed' -or
            $difference.CLI -ne [double]::Parse($shotTokens[9], $invariant) -or $difference.UE -ne $originalSpeed) {
            throw 'Perturbed input first-difference location or values are wrong'
        }
        $differenceJson | Set-Content -LiteralPath (Join-Path $Evidence 'input-perturbation-first-difference.json') -Encoding UTF8
        'CLI/UE four scenes PASS tolerance=0; deliberate input perturbation returned expected exit 1' |
            Add-Content -LiteralPath (Join-Path $Evidence 'summary.txt')
    }
    Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value 'Driver=0'
    Get-Content -LiteralPath (Join-Path $Evidence 'summary.txt') -Encoding UTF8
}
catch {
    $_ | Out-String | Set-Content -LiteralPath (Join-Path $Evidence 'driver-error.txt') -Encoding UTF8
    Add-Content -LiteralPath (Join-Path $Evidence 'exit-codes.txt') -Value 'Driver=1'
    throw
}
