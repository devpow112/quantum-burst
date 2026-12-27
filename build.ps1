[CmdletBinding()]
param(
  [ValidateRange(0, 99)]
  [int] $Revision = 99,
  [ValidateSet('Debug', 'Release', 'Clean', 'ASM')]
  [string] $BuildType = 'Release',
  [switch] $Rebuild
)

$ErrorActionPreference = 'Stop'

function Invoke-Native {
  param([string] $FilePath, [string[]] $Arguments)

  # stderr output from tools (e.g. ar) must not be treated as a failure in Windows PowerShell
  $ErrorActionPreference = 'Continue'

  & $FilePath @Arguments

  if ($LASTEXITCODE -ne 0) {
    throw "'$FilePath $Arguments' failed with exit code $LASTEXITCODE"
  }
}

$externalsRoot = Join-Path $PSScriptRoot 'externals'
$gameRoot = Join-Path $PSScriptRoot 'game'
$sgdkRoot = Join-Path $externalsRoot 'sgdk'
$make = Join-Path $sgdkRoot 'bin\make.exe'
$target = $BuildType.ToLowerInvariant()
$isBuild = $target -in 'debug', 'release'
$romFinal = Join-Path $gameRoot 'out\rom_final.bin'

# generate ROM header, only touching it when the contents change to avoid needless relinks
$culture = [Globalization.CultureInfo]::InvariantCulture
$now = Get-Date
$romHeaderPath = Join-Path $gameRoot 'src\rom_header.c'
$romHeader = [IO.File]::ReadAllText((Join-Path $gameRoot 'cfg\rom_header.c.in'))
$romHeader = $romHeader.Replace('{Year4Digits}', $now.ToString('yyyy', $culture))
$romHeader = $romHeader.Replace('{Month3Letters}', $now.ToString('MMM', $culture).ToUpperInvariant())
$romHeader = $romHeader.Replace('{Revision2Digits}', $Revision.ToString('00', $culture))

if (-not (Test-Path $romHeaderPath) -or [IO.File]::ReadAllText($romHeaderPath) -cne $romHeader) {
  [IO.File]::WriteAllText($romHeaderPath, $romHeader)
}

if (($isBuild -and $Rebuild) -or $target -eq 'clean') {
  Remove-Item $romFinal -ErrorAction SilentlyContinue
}

foreach ($patch in Get-ChildItem (Join-Path $externalsRoot '.patches\sgdk') -Filter '*.patch') {
  & {
    $ErrorActionPreference = 'Continue'
    git -C $sgdkRoot apply --reverse --check $patch.FullName 2>$null
  }

  if ($LASTEXITCODE -ne 0) {
    Write-Host "Applying $($patch.Name)"

    Invoke-Native 'git' '-C', $sgdkRoot, 'apply', '--whitespace=nowarn', $patch.FullName
  }
}

$originalPath = $env:Path
$env:Path = "$(Join-Path $sgdkRoot 'bin');$env:Path"

try {
  Push-Location $sgdkRoot

  try {
    Invoke-Native $make '-f', 'makelib.gen', $target
  } finally {
    Pop-Location
  }

  Push-Location $gameRoot

  try {
    $makefile = Join-Path $sgdkRoot 'makefile.gen'

    if ($isBuild -and $Rebuild) {
      Invoke-Native $make '-f', $makefile, 'clean'
    }

    Invoke-Native $make '-f', $makefile, $target
  } finally {
    Pop-Location
  }
} finally {
  $env:Path = $originalPath
}

if ($isBuild) {
  Write-Host 'Correcting checksum'

  Invoke-Native 'python' (Join-Path $externalsRoot 'sgcc\sgcc.py'), '-s', 'final', (Join-Path $gameRoot 'out\rom.bin')
}

Write-Host 'Build completed successfully'
