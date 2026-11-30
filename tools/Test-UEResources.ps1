param(
    [Parameter(Mandatory=$true)][string]$EngineRoot,
    [Parameter(Mandatory=$true)][string]$Run,
    [ValidateSet('create','validate')][string]$Mode = 'validate'
)
$ErrorActionPreference = 'Stop'
if ($Run -notmatch '^[a-zA-Z0-9-]+$') { throw 'Use a simple unique Run name.' }
$root = Split-Path $PSScriptRoot -Parent
$evidence = Join-Path $root "build-evidence/$Run"
if (Test-Path -LiteralPath $evidence) { throw 'Evidence already exists.' }
$version = Get-Content -LiteralPath (Join-Path $EngineRoot 'Engine/Build/Build.version') -Encoding UTF8 | ConvertFrom-Json
if ($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 8 -or $version.PatchVersion -ne 4 -or $version.IsPromotedBuild -ne 1 -or $version.BranchName -ne '++UE5+Release-5.8') {
    throw 'Use an actual installed UE5.8.4 release build.'
}
New-Item -ItemType Directory -Path $evidence -Force | Out-Null
$oldMode = [Environment]::GetEnvironmentVariable('SNOOKER_RESOURCE_MODE','Process')
$oldReport = [Environment]::GetEnvironmentVariable('SNOOKER_RESOURCE_REPORT','Process')
try {
    $env:SNOOKER_RESOURCE_MODE = $Mode
    $env:SNOOKER_RESOURCE_REPORT = Join-Path $evidence 'report.json'
    $arguments = @(
        (Join-Path $root 'UnrealProject/Snooker.uproject'),
        '-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities',
        '-run=pythonscript', "-script=$root/tools/ue/foundation_resources.py",
        '-unattended','-NullRHI','-nosound','-nop4','-Culture=en',"-abslog=$evidence/editor.log"
    )
    & (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') @arguments 2>&1 | Tee-Object -FilePath (Join-Path $evidence 'console.txt')
    $code = $LASTEXITCODE
    "resource-$Mode exit=$code" | Set-Content -LiteralPath (Join-Path $evidence 'exit-codes.txt')
    if ($code -ne 0) { throw "Unreal resource validation failed: exit $code" }
    $report = Get-Content -LiteralPath $env:SNOOKER_RESOURCE_REPORT -Encoding UTF8 | ConvertFrom-Json
    if ($report.status -ne 'passed' -or $report.assets.Count -ne 3 -or $report.folders.Count -ne 8) { throw 'Incomplete real UE resource report.' }
} finally {
    [Environment]::SetEnvironmentVariable('SNOOKER_RESOURCE_MODE',$oldMode,'Process')
    [Environment]::SetEnvironmentVariable('SNOOKER_RESOURCE_REPORT',$oldReport,'Process')
}
