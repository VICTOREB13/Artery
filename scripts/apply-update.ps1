param(
    [Parameter(Mandatory = $true)]
    [string]$ZipPath,
    [Parameter(Mandatory = $true)]
    [string]$TargetDir,
    [Parameter(Mandatory = $true)]
    [Alias("Pid")]
    [int]$TargetPid,
    [int]$TimeoutSec = 30
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path -LiteralPath $ZipPath)) {
    throw "Update archive not found: $ZipPath"
}
if (-not (Test-Path -LiteralPath $TargetDir)) {
    throw "Target directory not found: $TargetDir"
}

$deadline = (Get-Date).AddSeconds($TimeoutSec)
while ((Get-Date) -lt $deadline) {
    $proc = Get-Process -Id $TargetPid -ErrorAction SilentlyContinue
    if (-not $proc) { break }
    Start-Sleep -Milliseconds 250
}
if (Get-Process -Id $TargetPid -ErrorAction SilentlyContinue) {
    throw "Timed out waiting for Artery process $TargetPid to exit."
}

$stageRoot = Join-Path $env:LOCALAPPDATA "Artery\updates\stage-$TargetPid"
if (Test-Path -LiteralPath $stageRoot) {
    Remove-Item -LiteralPath $stageRoot -Recurse -Force
}
New-Item -ItemType Directory -Path $stageRoot -Force | Out-Null

$backupPairs = @()
try {
    Expand-Archive -LiteralPath $ZipPath -DestinationPath $stageRoot -Force

    $exeMatch = Get-ChildItem -LiteralPath $stageRoot -Filter "artery.exe" -File -Recurse | Select-Object -First 1
    if (-not $exeMatch) {
        throw "artery.exe was not found inside update archive."
    }
    $payloadDir = $exeMatch.Directory.FullName

    $managedItems = @("artery.exe", "WebView2Loader.dll", "assets", "scripts")
    foreach ($name in $managedItems) {
        $src = Join-Path $payloadDir $name
        if (-not (Test-Path -LiteralPath $src)) { continue }

        $dst = Join-Path $TargetDir $name
        $bak = "$dst.bak"
        if (Test-Path -LiteralPath $bak) {
            Remove-Item -LiteralPath $bak -Recurse -Force
        }
        if (Test-Path -LiteralPath $dst) {
            Move-Item -LiteralPath $dst -Destination $bak -Force
            $backupPairs += [pscustomobject]@{ Dst = $dst; Bak = $bak }
        }
        Move-Item -LiteralPath $src -Destination $dst -Force
    }

    foreach ($pair in $backupPairs) {
        if (Test-Path -LiteralPath $pair.Bak) {
            Remove-Item -LiteralPath $pair.Bak -Recurse -Force
        }
    }
} catch {
    foreach ($pair in $backupPairs) {
        if (Test-Path -LiteralPath $pair.Dst) {
            Remove-Item -LiteralPath $pair.Dst -Recurse -Force
        }
        if (Test-Path -LiteralPath $pair.Bak) {
            Move-Item -LiteralPath $pair.Bak -Destination $pair.Dst -Force
        }
    }
    throw
} finally {
    if (Test-Path -LiteralPath $stageRoot) {
        Remove-Item -LiteralPath $stageRoot -Recurse -Force
    }
}

$exePath = Join-Path $TargetDir "artery.exe"
if (Test-Path -LiteralPath $exePath) {
    Start-Process -FilePath $exePath -WorkingDirectory $TargetDir | Out-Null
}
