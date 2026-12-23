# Build, verify and package the native Win64 multi-DLL application. No downloads.
# Incremental examples:
#   .\build.ps1 ui       # rebuild only aoi_ui.dll
#   .\build.ps1 algo     # rebuild only aoi_algo.dll
#   .\build.ps1 core     # rebuild only aoi_core.dll
#   .\build.ps1 io       # rebuild only aoi_io.dll
#   .\build.ps1 app      # rebuild only AOIStudio.exe
#   .\build.ps1          # full build + CTest + package
[CmdletBinding()]
param(
    [ValidateSet('all','core','algo','ui','io','app')]
    [string]$Target = 'all',
    [ValidateRange(1,64)] [int]$Jobs = 8,
    [switch]$SkipPackage,
    [switch]$SkipTests,
    [switch]$Test
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
function Invoke-BuildTool {
    param([string]$Name, [string[]]$Arguments)
    & $Name @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Name failed with exit code $LASTEXITCODE" }
}
function Test-NativeImports {
    param([string]$Folder)
    $firstParty = @('SDL2.dll','aoi_core.dll','aoi_algo.dll','aoi_ui.dll','aoi_io.dll')
    $report = foreach ($name in 'AOIStudio.exe','aoi_core.dll','aoi_algo.dll','aoi_ui.dll','aoi_io.dll','SDL2.dll') {
        $image = Join-Path $Folder $name
        $imports = & objdump.exe -p $image
        if ($LASTEXITCODE -ne 0) { throw "Cannot read imports from $image" }
        $dependencies = foreach ($line in $imports) {
            if ($line -match 'DLL Name:\s+(.+?)\s*$') { $Matches[1] }
        }
        if (-not $dependencies) { throw "Empty import list in $image" }
        if ($name -eq 'AOIStudio.exe' -and $dependencies -notcontains 'SDL2.dll') {
            throw "The SDL2 link is missing"
        }
        foreach ($library in $dependencies) {
            if ($library -match '(webview|webengine|libcef|chrome|electron|tauri|mshtml|ieframe|webkit)') {
                throw "Unexpected browser dependency $library"
            }
            if ($firstParty -notcontains $library -and $library -notlike 'api-ms-win-*.dll' -and
                -not (Test-Path -LiteralPath (Join-Path $env:SystemRoot "System32\$library"))) {
                throw "Missing runtime dependency $library"
            }
            "$name -> $library"
        }
    }
    return $report
}
Push-Location $PSScriptRoot
try {
    foreach ($program in 'cmake.exe','ctest.exe','python.exe','ninja.exe','gcc.exe','windres.exe','objdump.exe') {
        Get-Command $program -ErrorAction Stop | Out-Null
    }
    if ((& gcc.exe -dumpmachine) -ne 'x86_64-w64-mingw32') { throw 'Use x64 MinGW-w64 GCC.' }
    $ninjaFile = Join-Path $PSScriptRoot 'build\build.ninja'
    if ($Target -eq 'all' -or -not (Test-Path -LiteralPath $ninjaFile)) {
        Invoke-BuildTool cmake.exe @('-S','.', '-B','build', '-G','Ninja',
            '-DCMAKE_C_COMPILER=gcc', '-DCMAKE_RC_COMPILER=windres', '-DCMAKE_BUILD_TYPE=Release')
    }
    $map = @{
        core = 'aoi_core'
        algo = 'aoi_algo'
        ui   = 'aoi_ui'
        io   = 'aoi_io'
        app  = 'AOIStudio'
    }
    if ($Target -eq 'all') {
        Invoke-BuildTool cmake.exe @('--build','build','--parallel',"$Jobs")
    } else {
        $sw = [System.Diagnostics.Stopwatch]::StartNew()
        Invoke-BuildTool cmake.exe @('--build','build','--target',$map[$Target],'--parallel',"$Jobs")
        $sw.Stop()
        Write-Host ("Incremental build [{0} -> {1}] finished in {2:N2}s" -f $Target, $map[$Target], $sw.Elapsed.TotalSeconds)
    }

    if (($Target -eq 'all' -or $Test) -and -not $SkipTests) {
        Invoke-BuildTool ctest.exe @('--test-dir','build','--output-on-failure')
        $null = Test-NativeImports 'build'
    }
    if ($Target -ne 'all' -or $SkipPackage) { return }

    $dist = Join-Path $PSScriptRoot 'dist'
    $stage = Join-Path $PSScriptRoot ('build\stage-' + [guid]::NewGuid().ToString('N'))
    $app = Join-Path $stage 'AOIStudio'
    $portable = Join-Path $dist 'AOIStudio'
    $zip = Join-Path $dist 'AOIStudio-win64.zip'
    New-Item -ItemType Directory -Path $dist -Force | Out-Null
    Invoke-BuildTool cmake.exe @('--install','build','--prefix',$app)
    Compress-Archive -LiteralPath $app -DestinationPath $zip -CompressionLevel Optimal -Force
    $check = Join-Path $stage 'extracted'
    Expand-Archive -LiteralPath $zip -DestinationPath $check -Force
    $unpacked = Join-Path $check 'AOIStudio'
    $exe = Join-Path $unpacked 'AOIStudio.exe'
    Test-NativeImports $unpacked | Set-Content -Encoding utf8 -LiteralPath (Join-Path $dist 'imports.txt')
    if ((Get-FileHash $exe).Hash -ne (Get-FileHash 'build\AOIStudio.exe').Hash) {
        throw 'The archived executable differs from the tested binary.'
    }
    $desktop = Join-Path $PSScriptRoot 'build\desktop_test.exe'
    $ipc = Join-Path $PSScriptRoot 'tests\ipc_test.py'
    Push-Location $check
    try {
        Invoke-BuildTool $desktop @($exe)
        Invoke-BuildTool python.exe @($ipc,$exe)
    } finally { Pop-Location }

    Invoke-BuildTool cmake.exe @('--install','build','--prefix',$portable)
    $shot = Get-ChildItem -LiteralPath (Join-Path $check 'self-test\desktop\Sandbox') -Filter '*-window-*.png' |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if (-not $shot -or $shot.Length -lt 30000) { throw 'The window snapshot is missing or blank.' }
    Copy-Item -LiteralPath $shot.FullName -Destination (Join-Path $dist 'inspection.png') -Force
    Add-Type -AssemblyName System.Drawing
    $frame = [System.Drawing.Bitmap]::FromFile((Join-Path $check 'self-test\desktop-teach.bmp'))
    try { $frame.Save((Join-Path $dist 'teach.png'),[System.Drawing.Imaging.ImageFormat]::Png) }
    finally { $frame.Dispose() }
    $sourceZip = Join-Path $dist 'AOIStudio-source.zip'
    Invoke-BuildTool cmake.exe @('-E','tar','cf',$sourceZip,'--format=zip','--',
        'CMakeLists.txt','build.ps1','README.md','.gitignore','.clang-format',
        'docs','src','tests','tools','third_party','sanitized')
    $hashes = foreach ($file in $zip,$sourceZip) {
        $hash = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant()
        "$hash  " + [System.IO.Path]::GetFileName($file)
    }
    $hashes | Set-Content -Encoding ascii -LiteralPath (Join-Path $dist 'SHA256SUMS')
    Write-Host "Verified $zip"
    Write-Host "Source archive $sourceZip"
} finally { Pop-Location }
