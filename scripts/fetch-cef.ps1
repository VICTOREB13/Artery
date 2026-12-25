# Downloads and stages the official precompiled Spotify CEF Minimal runtime (windows64)
# into %LOCALAPPDATA%\Artery\cef-sdk\ and a slim standalone dist\cef\ folder (es/en-US locales).
# Verifies SHA-1 against https://cef-builds.spotifycdn.com/index.json.

param(
    [string]$Version = "",
    [string]$OutDir = "",
    [string]$SdkRoot = "",
    [switch]$SkipDownload
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($OutDir)) { $OutDir = Join-Path $repoRoot "dist\cef" }
if ([string]::IsNullOrWhiteSpace($SdkRoot)) { $SdkRoot = Join-Path $env:LOCALAPPDATA "Artery\cef-sdk" }
$cacheDir = Join-Path $env:LOCALAPPDATA "Artery\cef-cache"

function Get-DirSizeMB {
    param([string]$Path)
    if (-not (Test-Path $Path)) { return 0.0 }
    $bytes = (Get-ChildItem -Path $Path -Recurse -File -Force -ErrorAction SilentlyContinue |
        Measure-Object -Property Length -Sum).Sum
    if ($null -eq $bytes) { $bytes = 0 }
    return [math]::Round(($bytes / 1MB), 2)
}

if (-not $SkipDownload) {
    Write-Output "[fetch-cef] Querying Spotify CEF automated builds index..."
    $idx = Invoke-RestMethod -Uri "https://cef-builds.spotifycdn.com/index.json" -TimeoutSec 30
    $candidates = $idx.windows64.versions | Where-Object { $_.channel -eq "stable" }
    if (-not [string]::IsNullOrWhiteSpace($Version)) {
        $chosen = $candidates | Where-Object { $_.cef_version -like "$Version*" } | Select-Object -First 1
    } else {
        $chosen = $candidates | Sort-Object {
            if ($_.chromium_version -match '^\d+\.\d+\.\d+\.\d+$') { [Version]$_.chromium_version } else { [Version]"0.0.0.0" }
        } -Descending | Select-Object -First 1
    }
    if (-not $chosen) { throw "No matching stable windows64 CEF build found." }
    $fileObj = $chosen.files | Where-Object { $_.type -eq "minimal" } | Select-Object -First 1
    if (-not $fileObj) { throw "No minimal archive found for CEF $($chosen.cef_version)." }

    $fileName = $fileObj.name
    $expectedSha1 = $fileObj.sha1.ToLowerInvariant()
    $url = "https://cef-builds.spotifycdn.com/" + [Uri]::EscapeDataString($fileName)
    # '+' in filename should stay unescaped or %2B — Spotify CDN accepts %2B, verify with fallback
    New-Item -ItemType Directory -Force -Path $cacheDir | Out-Null
    $archivePath = Join-Path $cacheDir $fileName

    if (-not (Test-Path $archivePath)) {
        Write-Output "[fetch-cef] Downloading $($chosen.cef_version) ($([math]::Round($fileObj.size / 1MB, 2)) MB)..."
        try {
            Invoke-WebRequest -Uri $url -OutFile $archivePath -UseBasicParsing -TimeoutSec 300
        } catch {
            $rawUrl = "https://cef-builds.spotifycdn.com/$fileName"
            Invoke-WebRequest -Uri $rawUrl -OutFile $archivePath -UseBasicParsing -TimeoutSec 300
        }
    } else {
        Write-Output "[fetch-cef] Using cached $archivePath"
    }

    $actualSha1 = (Get-FileHash -Algorithm SHA1 -Path $archivePath).Hash.ToLowerInvariant()
    if ($actualSha1 -ne $expectedSha1) {
        Remove-Item -Force $archivePath -ErrorAction SilentlyContinue
        throw "SHA-1 mismatch! expected=$expectedSha1 actual=$actualSha1"
    }
    Write-Output "[fetch-cef] SHA-1 verified: $actualSha1"

    $markerFile = Join-Path $SdkRoot ".artery-cef-version"
    if (-not (Test-Path $markerFile) -or (Get-Content $markerFile -Raw).Trim() -ne $chosen.cef_version) {
        if (Test-Path $SdkRoot) { Remove-Item -Recurse -Force $SdkRoot }
        $tmpExtract = Join-Path $env:LOCALAPPDATA "Artery\cef-extract-tmp"
        if (Test-Path $tmpExtract) { Remove-Item -Recurse -Force $tmpExtract }
        New-Item -ItemType Directory -Force -Path $tmpExtract | Out-Null
        Write-Output "[fetch-cef] Extracting $fileName via tar.exe ..."
        & tar.exe -xf $archivePath -C $tmpExtract
        if ($LASTEXITCODE -ne 0) { throw "tar.exe failed with exit $LASTEXITCODE" }
        $topDir = Get-ChildItem -Path $tmpExtract -Directory | Select-Object -First 1
        if (-not $topDir) { throw "Extracted archive has no root directory." }
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $SdkRoot) | Out-Null
        Move-Item -Path $topDir.FullName -Destination $SdkRoot
        Remove-Item -Recurse -Force $tmpExtract -ErrorAction SilentlyContinue
        Set-Content -Path $markerFile -Value $chosen.cef_version -NoNewline
    } else {
        Write-Output "[fetch-cef] SDK already extracted: $($chosen.cef_version)"
    }
}

$relDir = Join-Path $SdkRoot "Release"
$resDir = Join-Path $SdkRoot "Resources"
if (-not (Test-Path (Join-Path $relDir "libcef.dll"))) {
    throw "Missing libcef.dll in $relDir"
}

if (Test-Path $OutDir) { Remove-Item -Recurse -Force $OutDir }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

# Stage Release runtime files (skip link-time .lib/.exp/.pdb/.map and bootstrap*.exe)
Get-ChildItem -Path $relDir -Force | ForEach-Object {
    if ($_.PSIsContainer) {
        Copy-Item -Recurse -Force -Path $_.FullName -Destination (Join-Path $OutDir $_.Name)
    } elseif ($_.Name -in @("bootstrap.exe", "bootstrapc.exe")) {
        return
    } elseif ($_.Extension -notin @(".lib", ".exp", ".pdb", ".map")) {
        Copy-Item -Force -Path $_.FullName -Destination (Join-Path $OutDir $_.Name)
    }
}

# Stage Resources (keep only es/en locales)
if (Test-Path $resDir) {
    Get-ChildItem -Path $resDir -Force | ForEach-Object {
        if ($_.Name -eq "locales") { return }
        if ($_.PSIsContainer) {
            Copy-Item -Recurse -Force -Path $_.FullName -Destination (Join-Path $OutDir $_.Name)
        } else {
            Copy-Item -Force -Path $_.FullName -Destination (Join-Path $OutDir $_.Name)
        }
    }
    $srcLoc = Join-Path $resDir "locales"
    if (Test-Path $srcLoc) {
        $dstLoc = Join-Path $OutDir "locales"
        New-Item -ItemType Directory -Force -Path $dstLoc | Out-Null
        foreach ($loc in @("es.pak", "es-419.pak", "en-US.pak", "en-GB.pak")) {
            $lp = Join-Path $srcLoc $loc
            if (Test-Path $lp) { Copy-Item -Force -Path $lp -Destination (Join-Path $dstLoc $loc) }
        }
    }
}

# Build minimal dynamic-load subprocess helper dist\cef\artery_cef_sub.exe
$subSrc = Join-Path $repoRoot "packages\adapters\cef_win\c\artery_cef_sub.c"
$subInc = Join-Path $repoRoot "packages\adapters\cef_win\c"
$subOut = Join-Path $OutDir "artery_cef_sub.exe"
$bloodEnv = Join-Path $repoRoot "scripts\blood-env.ps1"
if (Test-Path $subSrc) {
    if (Test-Path $bloodEnv) { . $bloodEnv }
    $clangCmd = Get-Command clang -ErrorAction SilentlyContinue
    if (-not $clangCmd) {
        throw "Scoop clang not found; run scripts\blood-env.ps1 environment setup."
    }
    Write-Output "[fetch-cef] Compiling artery_cef_sub.exe with $($clangCmd.Source)..."
    & $clangCmd.Source -std=c23 -O2 -DWIN32_LEAN_AND_MEAN -DNOMINMAX -DUNICODE -D_UNICODE `
        -I"$subInc" "$subSrc" -o "$subOut" `
        -lkernel32 -luser32 "-Wl,/SUBSYSTEM:WINDOWS"
    if ($LASTEXITCODE -ne 0) {
        throw "Failed to compile artery_cef_sub.exe (exit $LASTEXITCODE)"
    }
    $subKB = [math]::Round((Get-Item $subOut).Length / 1KB, 1)
    Write-Output "[fetch-cef] Built dist\cef\artery_cef_sub.exe ($subKB KB)"
}

$cefMB = Get-DirSizeMB -Path $OutDir
$incMB = Get-DirSizeMB -Path (Join-Path $SdkRoot "include\capi")
$intMB = Get-DirSizeMB -Path (Join-Path $SdkRoot "include\internal")
Write-Output "[fetch-cef] Staged dist\cef: $cefMB MB"
Write-Output "[fetch-cef] SDK headers: capi=$incMB MB, internal=$intMB MB"
Get-ChildItem $OutDir -Force | ForEach-Object {
    $m = if ($_.PSIsContainer) { Get-DirSizeMB $_.FullName } else { [math]::Round($_.Length / 1MB, 2) }
    [PSCustomObject]@{ Name = $_.Name; MB = $m }
} | Sort-Object MB -Descending | Select-Object -First 15 | Format-Table -AutoSize
