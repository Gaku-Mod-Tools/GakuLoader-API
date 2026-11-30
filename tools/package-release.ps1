#Requires -Version 5.1
param(
    [string]$OutDir
)

$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($OutDir)) {
    $OutDir = Join-Path $repoRoot 'dist'
}

$verifyScript = Join-Path $PSScriptRoot 'verify-manifest.ps1'
& $verifyScript
if ($LASTEXITCODE -ne 0) {
    throw "Manifest check failed with exit code $LASTEXITCODE"
}

$manifest = Get-Content (Join-Path $repoRoot 'manifest.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$version = $manifest.version
$channel = $manifest.channel
$packageName = "GakuLoader-API-$version-$channel"
if ($channel -eq 'developer-preview') {
    $packageName = "GakuLoader-API-$version-preview"
}

$stageParent = Join-Path ([System.IO.Path]::GetTempPath()) ("gaku_api_pkg_" + [System.Guid]::NewGuid().ToString('N'))
$stageDir = Join-Path $stageParent $packageName
New-Item -ItemType Directory -Path $stageDir -Force | Out-Null

try {
    $rootFiles = @(
        'LICENSE',
        'README.md',
        'README.en.md',
        'CHANGELOG.md',
        'manifest.json',
        'CMakeLists.txt'
    )
    foreach ($file in $rootFiles) {
        $src = Join-Path $repoRoot $file
        if (-not (Test-Path $src)) {
            throw "Missing required release file: $src"
        }
        [System.IO.File]::Copy($src, (Join-Path $stageDir $file), $true)
    }

    $dirs = @('include', 'spec', 'examples', 'cmake', 'msbuild')
    foreach ($dir in $dirs) {
        $srcDir = Join-Path $repoRoot $dir
        if (-not (Test-Path $srcDir)) {
            throw "Missing required release directory: $srcDir"
        }
        Copy-Item -Path $srcDir -Destination (Join-Path $stageDir $dir) -Recurse -Force
    }

    if (-not (Test-Path $OutDir)) {
        New-Item -ItemType Directory -Path $OutDir -Force | Out-Null
    }

    $zipPath = Join-Path $OutDir "$packageName.zip"
    if (Test-Path $zipPath) {
        Remove-Item -Path $zipPath -Force
    }
    Compress-Archive -Path $stageDir -DestinationPath $zipPath -CompressionLevel Optimal -Force

    $hash = (Get-FileHash -Path $zipPath -Algorithm SHA256).Hash.ToUpperInvariant()
    $shaPath = "$zipPath.sha256"
    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllText($shaPath, "$hash  $packageName.zip`n", $utf8NoBom)

    Write-Host "Packaged: $zipPath" -ForegroundColor Green
    Write-Host "SHA256:   $hash" -ForegroundColor Green
} finally {
    if (Test-Path $stageParent) {
        Remove-Item -Path $stageParent -Recurse -Force -ErrorAction SilentlyContinue
    }
}
