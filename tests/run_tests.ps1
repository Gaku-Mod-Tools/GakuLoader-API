#Requires -Version 5.1
param()

$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent $PSScriptRoot
$includeDir = Join-Path $repoRoot 'include'
$buildRoot = Join-Path $repoRoot 'build\test-runner'

function Find-VcVars64 {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path $vswhere) {
        $installPath = & $vswhere -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2>$null
        if (-not [string]::IsNullOrWhiteSpace($installPath)) {
            $candidate = Join-Path $installPath 'VC\Auxiliary\Build\vcvars64.bat'
            if (Test-Path $candidate) {
                return $candidate
            }
        }
    }

    $known = @(
        'D:\Program Files\Microsoft Visual Studio\18\Insiders\VC\Auxiliary\Build\vcvars64.bat',
        'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat',
        'C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat',
        'C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat'
    )
    foreach ($item in $known) {
        if (Test-Path $item) {
            return $item
        }
    }

    return $null
}

function Find-CMakeExe {
    $cmd = Get-Command cmake -ErrorAction SilentlyContinue
    if ($cmd) {
        return $cmd.Source
    }
    $known = @(
        'D:\Program Files\Microsoft Visual Studio\18\Insiders\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe',
        'C:\Program Files\CMake\bin\cmake.exe'
    )
    foreach ($item in $known) {
        if (Test-Path $item) {
            return $item
        }
    }
    return $null
}

function Invoke-BatchCommand {
    param([Parameter(Mandatory = $true)][string]$CommandLine)
    $tmpBat = Join-Path ([System.IO.Path]::GetTempPath()) ("gaku_api_test_" + [System.Guid]::NewGuid().ToString('N') + '.bat')
    $ascii = New-Object System.Text.ASCIIEncoding
    [System.IO.File]::WriteAllText($tmpBat, "@echo off`r`n$CommandLine`r`n", $ascii)
    try {
        & cmd.exe /c $tmpBat
        if ($LASTEXITCODE -ne 0) {
            throw "Command failed with exit code $LASTEXITCODE`: $CommandLine"
        }
    } finally {
        Remove-Item -Path $tmpBat -Force -ErrorAction SilentlyContinue
    }
}

$vcvars = Find-VcVars64
if ([string]::IsNullOrWhiteSpace($vcvars)) {
    throw "Could not locate vcvars64.bat for MSVC x64 toolchain."
}
$cmakeExe = Find-CMakeExe
if ([string]::IsNullOrWhiteSpace($cmakeExe)) {
    throw "Could not locate cmake.exe."
}
$cmakeDir = Split-Path -Parent $cmakeExe
$ctestExe = Join-Path $cmakeDir 'ctest.exe'

if (Test-Path $buildRoot) {
    Remove-Item -Path $buildRoot -Recurse -Force
}
New-Item -ItemType Directory -Path $buildRoot -Force | Out-Null

Write-Host "[1/5] Validating manifest.json integrity..." -ForegroundColor Cyan
$verifyScript = Join-Path $repoRoot 'tools\verify-manifest.ps1'
& $verifyScript
if ($LASTEXITCODE -ne 0) {
    throw "Manifest integrity check failed."
}

Write-Host "[2/5] Building & running C11 ABI layout test (/TC /std:c11 /W4 /WX)..." -ForegroundColor Cyan
$cTestExe = Join-Path $buildRoot 'c_abi_layout_test.exe'
$cTestSrc = Join-Path $repoRoot 'tests\c_abi_layout_test.c'
Invoke-BatchCommand @"
call "$vcvars" >nul
cl /nologo /TC /std:c11 /utf-8 /W4 /WX /I"$includeDir" "$cTestSrc" /Fe:"$cTestExe" /Fo:"$buildRoot\c_abi_layout_test.obj"
if errorlevel 1 exit /b 1
"$cTestExe"
"@

Write-Host "[3/5] Building & running C++20 compatibility test (/std:c++20 /W4 /WX)..." -ForegroundColor Cyan
$cppTestExe = Join-Path $buildRoot 'cpp_compat_test.exe'
$cppTestSrc = Join-Path $repoRoot 'tests\cpp_compat_test.cpp'
Invoke-BatchCommand @"
call "$vcvars" >nul
cl /nologo /std:c++20 /EHsc /utf-8 /W4 /WX /I"$includeDir" "$cppTestSrc" /Fe:"$cppTestExe" /Fo:"$buildRoot\cpp_compat_test.obj"
if errorlevel 1 exit /b 1
"$cppTestExe"
"@

Write-Host "[4/5] Compile-checking C11 examples (/TC /std:c11 /W4 /WX /c)..." -ForegroundColor Cyan
$ex1 = Join-Path $repoRoot 'examples\minimal_plugin.c'
$ex2 = Join-Path $repoRoot 'examples\camera_provider_example.c'
Invoke-BatchCommand @"
call "$vcvars" >nul
cl /nologo /TC /std:c11 /utf-8 /W4 /WX /c /I"$includeDir" "$ex1" /Fo:"$buildRoot\minimal_plugin.obj"
if errorlevel 1 exit /b 1
cl /nologo /TC /std:c11 /utf-8 /W4 /WX /c /I"$includeDir" "$ex2" /Fo:"$buildRoot\camera_provider_example.obj"
"@

Write-Host "[5/5] Testing CMake INTERFACE target & CTest..." -ForegroundColor Cyan
$cmakeBuild = Join-Path $buildRoot 'cmake-build'
$cmakeInstall = Join-Path $buildRoot 'cmake-install'
Invoke-BatchCommand @"
call "$vcvars" >nul
"$cmakeExe" -S "$repoRoot" -B "$cmakeBuild" -DGAKULOADER_API_BUILD_TESTS=ON -DCMAKE_INSTALL_PREFIX="$cmakeInstall"
if errorlevel 1 exit /b 1
"$cmakeExe" --build "$cmakeBuild" --config Release
if errorlevel 1 exit /b 1
"$ctestExe" --test-dir "$cmakeBuild" -C Release --output-on-failure
if errorlevel 1 exit /b 1
"$cmakeExe" --install "$cmakeBuild" --config Release
"@

Write-Host "All GakuLoader-API checks passed." -ForegroundColor Green
exit 0
