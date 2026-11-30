#Requires -Version 5.1
[CmdletBinding(DefaultParameterSetName = 'Verify')]
param(
    [Parameter(ParameterSetName = 'UpdateManifest')]
    [switch]$UpdateManifest
)

$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent $PSScriptRoot
$includeDir = Join-Path $repoRoot 'include'
$manifestPath = Join-Path $repoRoot 'manifest.json'

if (-not (Test-Path $includeDir)) {
    throw "Missing include directory: $includeDir"
}
if (-not (Test-Path $manifestPath)) {
    throw "Missing manifest.json: $manifestPath"
}

function Get-FileSha256Hex {
    param([Parameter(Mandatory = $true)][string]$Path)
    $sha = [System.Security.Cryptography.SHA256]::Create()
    try {
        $stream = [System.IO.File]::OpenRead($Path)
        try {
            $hashBytes = $sha.ComputeHash($stream)
            return ([System.BitConverter]::ToString($hashBytes)).Replace('-', '').ToUpperInvariant()
        } finally {
            $stream.Dispose()
        }
    } finally {
        $sha.Dispose()
    }
}

function Test-CleanLfAndNoBom {
    param([Parameter(Mandatory = $true)][string]$Path)
    $bytes = [System.IO.File]::ReadAllBytes($Path)
    if ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF) {
        return 'has UTF-8 BOM'
    }
    for ($i = 0; $i -lt $bytes.Length - 1; $i++) {
        if ($bytes[$i] -eq 13 -and $bytes[$i + 1] -eq 10) {
            return 'contains CRLF'
        }
    }
    return $null
}

$manifest = Get-Content -Path $manifestPath -Raw -Encoding UTF8 | ConvertFrom-Json
$canonicalHeaders = @{}
$diskHeaders = Get-ChildItem -Path $includeDir -File | Sort-Object Name

foreach ($diskFile in $diskHeaders) {
    $lineIssue = Test-CleanLfAndNoBom -Path $diskFile.FullName
    if ($null -ne $lineIssue) {
        throw "Canonical header $($diskFile.Name) $lineIssue"
    }
    $canonicalHeaders[$diskFile.Name] = [PSCustomObject]@{
        Name   = $diskFile.Name
        Path   = $diskFile.FullName
        Size   = [int64]$diskFile.Length
        Sha256 = Get-FileSha256Hex -Path $diskFile.FullName
    }
}

if ($UpdateManifest) {
    $manifestFiles = @()
    foreach ($entry in $manifest.headers) {
        if (-not $canonicalHeaders.ContainsKey($entry.file)) {
            throw "manifest.json lists missing header: $($entry.file)"
        }
        $info = $canonicalHeaders[$entry.file]
        $entry.size = $info.Size
        $entry.sha256 = $info.Sha256
        $manifestFiles += $entry.file
    }

    foreach ($name in $canonicalHeaders.Keys) {
        if ($manifestFiles -notcontains $name) {
            throw "include/ contains unlisted header: $name"
        }
    }

    $json = ($manifest | ConvertTo-Json -Depth 6).Replace("`r`n", "`n") + "`n"
    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllText($manifestPath, $json, $utf8NoBom)
    Write-Host "Updated manifest.json ($($manifest.headers.Count) headers)." -ForegroundColor Green
    exit 0
}

$errors = 0
$seenManifest = @{}
foreach ($entry in $manifest.headers) {
    $seenManifest[$entry.file] = $true
    if (-not $canonicalHeaders.ContainsKey($entry.file)) {
        Write-Host "[ERROR] manifest entry missing from include/: $($entry.file)" -ForegroundColor Red
        $errors++
        continue
    }
    $info = $canonicalHeaders[$entry.file]
    if ([string]::IsNullOrWhiteSpace($entry.sha256)) {
        Write-Host "[ERROR] manifest sha256 is empty for $($entry.file)" -ForegroundColor Red
        $errors++
    } elseif ($entry.sha256.ToUpperInvariant() -ne $info.Sha256) {
        Write-Host "[ERROR] manifest sha256 mismatch for $($entry.file): manifest=$($entry.sha256) disk=$($info.Sha256)" -ForegroundColor Red
        $errors++
    }
    if ([int64]$entry.size -ne $info.Size) {
        Write-Host "[ERROR] manifest size mismatch for $($entry.file): manifest=$($entry.size) disk=$($info.Size)" -ForegroundColor Red
        $errors++
    }
}

foreach ($name in $canonicalHeaders.Keys) {
    if (-not $seenManifest.ContainsKey($name)) {
        Write-Host "[ERROR] include/ header missing from manifest.json: $name" -ForegroundColor Red
        $errors++
    }
}

if ($errors -gt 0) {
    throw "Manifest validation failed with $errors error(s)."
}

Write-Host "[OK] manifest.json matches include/ ($($canonicalHeaders.Count) headers)." -ForegroundColor Green
exit 0
