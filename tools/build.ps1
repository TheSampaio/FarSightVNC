<#
.SYNOPSIS
  Builds FarSightVNC with CMake (CMakePresets.json).

.DESCRIPTION
  Configures and builds the CMake presets <platform>-<configuration> (for example
  x64-release) with the Visual Studio 18 2026 generator and writes the configure
  and the MSBuild log of each configuration to -LogDir (build-logs\ by default).
  With no arguments it builds every target (viewer, updater, server, libraries
  and tests) in x64 Release. The binaries land in
  build\bin\<platform>\<configuration>\ (fsvncviewer.exe, fsvncupdater.exe,
  tvnserver.exe, the test programs, ...); the CMake build trees are in
  build\cmake\<preset>\.

  Requires CMake 4.2 or later (the "Visual Studio 18 2026" generator) and Visual
  Studio with the MSVC v145 toolset and a Windows 10/11 SDK. FarSightVNC is
  64-bit only: x64 is the default and the only supported platform (the Win32
  presets remain but are unsupported).

  -Project takes one or more CMake targets. A comma separated string is split,
  so both "-Project a,b,c" with powershell -File and "-Project a, b, c" with
  powershell -Command (or from a PowerShell prompt) work.

.EXAMPLE
  .\tools\build.ps1
  .\tools\build.ps1 -Configuration Debug
  .\tools\build.ps1 -Configurations Release, Debug -Target Rebuild
  .\tools\build.ps1 -Project updater-test, farsight-updater, tvnviewer
  .\tools\build.ps1 -Project viewer-keyboard-test -Test
#>
param(
  [Alias('Configuration')]
  [ValidateSet('Release', 'Debug')]
  [string[]]$Configurations = @('Release'),
  [Alias('Platform')]
  [ValidateSet('x64', 'Win32')]
  [string[]]$Platforms = @('x64'),
  [ValidateSet('Build', 'Rebuild', 'Clean')]
  [string]$Target = 'Build',
  # CMake targets to build (empty: all). Accepts a list or a comma separated string.
  [string[]]$Project = @(),
  # Run the CTest tests after a successful build (with -Project, only the
  # tests whose name is one of the targets).
  [switch]$Test,
  [string]$LogDir = (Join-Path $PSScriptRoot '..\build-logs')
)

$ErrorActionPreference = 'Stop'
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path

$cmake = Get-Command cmake -ErrorAction SilentlyContinue
if (-not $cmake) {
  # Visual Studio ships CMake; use it when cmake is not in PATH.
  $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
  if (Test-Path $vswhere) {
    $vs = & $vswhere -latest -products * -property installationPath
    $candidate = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
    if ($vs -and (Test-Path $candidate)) { $cmake = Get-Command $candidate }
  }
}
if (-not $cmake) { throw 'cmake not found. Install CMake 4.2+ or Visual Studio with the C++ CMake tools.' }
$cmake = $cmake.Source
$ctest = Join-Path (Split-Path $cmake) 'ctest.exe'

$targets = @($Project | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })

New-Item -ItemType Directory -Force $LogDir | Out-Null
$failed = @()

Push-Location $repoRoot
try {
  foreach ($configuration in $Configurations) {
    foreach ($platform in $Platforms) {
      $preset = "$platform-$configuration".ToLowerInvariant()
      $log = Join-Path $LogDir "$platform-$configuration.log"
      $configureLog = Join-Path $LogDir "$platform-$configuration.configure.log"
      $what = if ($targets.Count -gt 0) { $targets -join ', ' } else { 'all targets' }
      Write-Host "==> $configuration|$platform ($Target $what)"

      & $cmake --preset $preset 2>&1 | ForEach-Object { "$_" } | Out-File -Encoding utf8 $configureLog
      if ($LASTEXITCODE -ne 0) {
        Get-Content $configureLog -Tail 20 | Write-Host
        $failed += "$configuration|$platform (configure)"
        continue
      }

      $buildArgs = @('--build', '--preset', $preset)
      if ($Target -eq 'Clean') {
        $buildArgs += @('--target', 'clean')
      } else {
        if ($Target -eq 'Rebuild') { $buildArgs += '--clean-first' }
        if ($targets.Count -gt 0) { $buildArgs += '--target'; $buildArgs += $targets }
      }
      # MSBuild prints a minimal console log and writes the normal one to $log.
      $buildArgs += @('--', '/m', '/nologo', '/v:minimal', "/flp:logfile=$log;verbosity=normal")
      & $cmake @buildArgs
      if ($LASTEXITCODE -ne 0) { $failed += "$configuration|$platform"; continue }

      if ($Test -and $Target -ne 'Clean') {
        # With -Project, only the tests named like the targets that were built.
        $testArgs = @('--preset', $preset)
        if ($targets.Count -gt 0) { $testArgs += @('-R', "^($(($targets | ForEach-Object { [regex]::Escape($_) }) -join '|'))$") }
        & $ctest @testArgs
        if ($LASTEXITCODE -ne 0) { $failed += "$configuration|$platform (tests)" }
      }
    }
  }
} finally {
  Pop-Location
}

if ($failed.Count -gt 0) {
  Write-Error "Build failed for: $($failed -join ', '). See logs in $LogDir"
  exit 1
}
Write-Host 'All requested configurations built successfully.'
