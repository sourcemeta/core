param(
  [string]$Before,
  [Parameter(Mandatory=$true,Position=0)]
  [string]$Driver,
  [Parameter(Mandatory=$true,Position=1)]
  [int]$ExpectedExit,
  [Parameter(Mandatory=$true,Position=2)]
  [string]$ExpectedOutput,
  [Parameter(ValueFromRemainingArguments=$true)]
  [string[]]$Rest
)

$Work = $null
try {
  if ($Before) {
    $Work = Join-Path ([System.IO.Path]::GetTempPath()) ([System.Guid]::NewGuid().ToString())
    New-Item -ItemType Directory -Path $Work -ErrorAction Stop | Out-Null
    Push-Location $Work
    try {
      & $Before
    } finally {
      Pop-Location
    }
    $Rest += @("--environment", "FIXTURE=$Work")
  }

  $Output = & $Driver @Rest 2>&1 | ForEach-Object { "$_" } | Out-String
  $ExitCode = $LASTEXITCODE

  if ($ExitCode -ne $ExpectedExit) {
    Write-Error "FAIL: Expected exit code $ExpectedExit, got $ExitCode"
    Write-Error $Output
    exit 1
  }

  $Expected = Get-Content -Raw $ExpectedOutput
  $ActualNormalized = ($Output -replace "`r`n", "`n").TrimEnd("`n")
  $ExpectedNormalized = ($Expected -replace "`r`n", "`n").TrimEnd("`n")

  if ($ActualNormalized -ne $ExpectedNormalized) {
    Write-Error "FAIL: Output did not match $ExpectedOutput"
    Write-Error "Expected:`n$ExpectedNormalized"
    Write-Error "Got:`n$ActualNormalized"
    exit 1
  }

  exit 0
} finally {
  if ($Work) {
    Remove-Item -LiteralPath $Work -Recurse -Force -ErrorAction Stop
  }
}
