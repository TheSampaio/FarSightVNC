<#
.SYNOPSIS
  Generates an ECDSA P-256 key pair for signing FarSightVNC update manifests.

.DESCRIPTION
  Writes update-key-<Id>.private.blob (BCRYPT_ECCPRIVATE_BLOB, ACL restricted
  to the current user) and update-key-<Id>.public.blob (BCRYPT_ECCPUBLIC_BLOB,
  72 bytes) into -OutDirectory, then prints the public blob as a C++ byte
  array to paste into libs/updater/TrustedKeys.cpp.

  When the script creates -OutDirectory, the directory is also restricted to
  the current user (inheritance removed, full control for the user only). The
  private key file never keeps an inherited ACE: the script checks the icacls
  output after restricting it and fails if any "(I)" entry remains. An
  existing directory is left as it is.

  The private key must never enter the repository: the script refuses an
  output directory inside the repository and refuses to overwrite files.
  Keep an offline backup of the private blob; losing it means users must
  update manually once.

.PARAMETER OutDirectory
  Where the key files are written (created if missing), for example
  $env:USERPROFILE\.farsightvnc-signing

.PARAMETER Id
  Key id used in the file names (default 1).

.EXAMPLE
  .\tools\release\New-UpdateSigningKey.ps1 -OutDirectory "$env:USERPROFILE\.farsightvnc-signing"
#>
param(
  [Parameter(Mandatory = $true)]
  [string]$OutDirectory,
  [ValidatePattern('^[A-Za-z0-9]+$')]
  [string]$Id = '1'
)

$ErrorActionPreference = 'Stop'

function Test-IsInside([string]$Path, [string]$Root) {
  $full = [System.IO.Path]::GetFullPath($Path).TrimEnd('\')
  $base = [System.IO.Path]::GetFullPath($Root).TrimEnd('\')
  return ($full.Equals($base, [System.StringComparison]::OrdinalIgnoreCase) -or
    $full.StartsWith($base + '\', [System.StringComparison]::OrdinalIgnoreCase))
}

# Fails if icacls lists an inherited ("(I)") entry for Path.
function Assert-NoInheritedAce([string]$Path) {
  $listing = & icacls.exe $Path
  if ($LASTEXITCODE -ne 0) { throw "icacls could not read the ACL of $Path (exit $LASTEXITCODE)" }
  $inherited = @($listing | Where-Object { $_ -match '\(I\)' })
  if ($inherited.Count -gt 0) {
    throw "The ACL of $Path still has inherited entries: $($inherited -join '; ')"
  }
}

try {
  $repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
  if (Test-IsInside $OutDirectory $repoRoot) {
    throw "Refusing to write a private key inside the repository ($repoRoot). Choose a directory outside it."
  }
  $outFull = [System.IO.Path]::GetFullPath($OutDirectory)
  $privatePath = Join-Path $outFull "update-key-$Id.private.blob"
  $publicPath = Join-Path $outFull "update-key-$Id.public.blob"
  foreach ($path in @($privatePath, $publicPath)) {
    if (Test-Path -LiteralPath $path) { throw "Refusing to overwrite existing file: $path" }
  }
  $createdDirectory = -not (Test-Path -LiteralPath $outFull)
  New-Item -ItemType Directory -Force -Path $outFull | Out-Null
  $sid = [System.Security.Principal.WindowsIdentity]::GetCurrent().User.Value
  if ($createdDirectory) {
    # A new key directory: current user only, nothing inherited from the parent.
    & icacls.exe $outFull /inheritance:r /grant:r "*${sid}:(OI)(CI)F" | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "icacls failed (exit $LASTEXITCODE); the key directory ACL was not restricted: $outFull" }
    Assert-NoInheritedAce $outFull
  }

  # ECDsaCng(256) creates an ECDSA P-256 key. (CngKey.Create with explicit
  # parameters fails with "Object already exists" on some systems.)
  $ecdsa = New-Object System.Security.Cryptography.ECDsaCng 256
  try {
    $privateBlob = $ecdsa.Key.Export([System.Security.Cryptography.CngKeyBlobFormat]::EccPrivateBlob)
    $publicBlob = $ecdsa.Key.Export([System.Security.Cryptography.CngKeyBlobFormat]::EccPublicBlob)
  } finally {
    $ecdsa.Dispose()
  }
  if ($publicBlob.Length -ne 72) { throw "Unexpected public blob size $($publicBlob.Length) (expected 72)." }

  # The private blob is never written with a permissive ACL, also in an
  # existing directory: it goes into a fresh sub-directory that is already
  # restricted to the current user, gets its own explicit ACL there and is
  # then moved (a rename on the same volume keeps that ACL) to its name.
  $staging = Join-Path $outFull ('.new-key-' + [Guid]::NewGuid().ToString('N'))
  New-Item -ItemType Directory -Path $staging | Out-Null
  try {
    & icacls.exe $staging /inheritance:r /grant:r "*${sid}:(OI)(CI)F" | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "icacls failed (exit $LASTEXITCODE); the staging directory ACL was not restricted: $staging" }
    Assert-NoInheritedAce $staging
    $stagedPrivate = Join-Path $staging 'private.blob'
    [System.IO.File]::WriteAllBytes($stagedPrivate, $privateBlob)
    # Private key: current user only, no inherited entry.
    & icacls.exe $stagedPrivate /inheritance:r /grant:r "*${sid}:(R,W)" | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "icacls failed (exit $LASTEXITCODE); the private key ACL was not restricted: $stagedPrivate" }
    Assert-NoInheritedAce $stagedPrivate
    [System.IO.File]::Move($stagedPrivate, $privatePath)
  } finally {
    Remove-Item -LiteralPath $staging -Recurse -Force -ErrorAction SilentlyContinue
  }
  Assert-NoInheritedAce $privatePath
  [System.IO.File]::WriteAllBytes($publicPath, $publicBlob)

  Write-Host "Private key : $privatePath (keep offline, back it up, never commit it)"
  Write-Host "Public key  : $publicPath"
  Write-Host ''
  Write-Host "// Key $Id - generated $(Get-Date -Format 'yyyy-MM-dd'). BCRYPT_ECCPUBLIC_BLOB, ECDSA P-256."
  Write-Host "constexpr std::uint8_t kKey$Id[72] = {"
  $lines = @()
  for ($i = 0; $i -lt $publicBlob.Length; $i += 12) {
    $count = [Math]::Min(12, $publicBlob.Length - $i)
    $lines += '    ' + ((0..($count - 1) | ForEach-Object { '0x{0:x2}' -f $publicBlob[$i + $_] }) -join ', ')
  }
  Write-Host (($lines -join ",`n") + '};')
} catch {
  [Console]::Error.WriteLine("New-UpdateSigningKey failed: $($_.Exception.Message)")
  exit 1
}
