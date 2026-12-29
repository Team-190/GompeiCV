<#
.SYNOPSIS
    Checks (and where possible installs) the GompeiLens build toolchain on
    Windows, at the versions pinned in versions.json.

.DESCRIPTION
    Needs Visual Studio 2022 (or the Build Tools) with the "Desktop development
    with C++" workload; that one is not installed here. CMake and Ninja are
    installed with winget if they're missing. Run the build itself from a
    Developer PowerShell (CI uses ilammy/msvc-dev-cmd).

.EXAMPLE
    .\scripts\setup-windows.ps1
#>
[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$versions = Get-Content versions.json -Raw | ConvertFrom-Json

function Test-Command($name) { [bool](Get-Command $name -ErrorAction SilentlyContinue) }

function Install-IfMissing($command, $wingetId) {
    if (-not (Test-Command $command)) {
        if (-not (Test-Command winget)) {
            throw "$command is missing and winget isn't available to install it ($wingetId)."
        }
        Write-Host "Installing $wingetId with winget..."
        winget install --id $wingetId --exact --silent --accept-package-agreements --accept-source-agreements
        $env:Path = [Environment]::GetEnvironmentVariable('Path', 'Machine') + ';' +
                    [Environment]::GetEnvironmentVariable('Path', 'User')
    }
}

function Assert-MinVersion($name, [string]$have, [string]$want) {
    if ([version]$have -lt [version]$want) {
        throw "$name $have is older than $want (versions.json)"
    }
    Write-Host "ok: $name $have (>= $want)"
}

Install-IfMissing cmake 'Kitware.CMake'
Install-IfMissing ninja 'Ninja-build.Ninja'

$cmakeVersion = ((cmake --version)[0] -split ' ')[2] -replace '-.*$', ''
Assert-MinVersion 'cmake' $cmakeVersion $versions.toolchain.cmake_min
$ninjaVersion = (ninja --version).Trim()
Assert-MinVersion 'ninja' $ninjaVersion $versions.toolchain.ninja_min

if (Test-Command cl) {
    # cl prints its banner to stderr: "... Compiler Version 19.44.35211 for x64"
    $banner = (cmd /c 'cl 2>&1') -join ' '
    if ($banner -match 'Version (\d+\.\d+)') {
        Assert-MinVersion 'msvc' $Matches[1] $versions.toolchain.msvc_min
    } else {
        Write-Warning "Couldn't read the MSVC version from: $banner"
    }
} else {
    Write-Warning ("cl.exe isn't on PATH. Install Visual Studio 2022 or the Build Tools with " +
                   "'Desktop development with C++', then run from a Developer PowerShell.")
}
