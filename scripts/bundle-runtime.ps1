# Stages a self-contained, slimmed Chromium (WebView2) runtime inside dist\runtime\
# so Artery runs independently of the system-wide EdgeWebView installation.
# Accepts an optional official Microsoft Fixed Version .cab via -CabPath, or copies
# from the local installed EdgeWebView runtime directory while stripping Edge bloat.

param(
    [string]$CabPath = "",
    [string]$OutDir = "",
    [string]$SourceDir = ""
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($OutDir)) {
    $OutDir = Join-Path $repoRoot "dist\runtime"
}

function Get-DirSizeMB {
    param([string]$Path)
    if (-not (Test-Path $Path)) { return 0.0 }
    $bytes = (Get-ChildItem -Path $Path -Recurse -File -Force -ErrorAction SilentlyContinue |
        Measure-Object -Property Length -Sum).Sum
    if ($null -eq $bytes) { $bytes = 0 }
    return [math]::Round(($bytes / 1MB), 2)
}

$tempExpand = $null
try {
    if (-not [string]::IsNullOrWhiteSpace($CabPath)) {
        if (-not (Test-Path $CabPath)) { throw "CAB not found: $CabPath" }
        $tempExpand = Join-Path $env:TEMP ("artery-wv2-cab-" + [guid]::NewGuid().ToString("N"))
        New-Item -ItemType Directory -Force -Path $tempExpand | Out-Null
        Write-Output "[bundle-runtime] Expanding $CabPath ..."
        & expand.exe $CabPath "-F:*" $tempExpand | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "expand.exe failed with exit $LASTEXITCODE" }
        $exeFound = Get-ChildItem -Path $tempExpand -Recurse -Filter "msedgewebview2.exe" | Select-Object -First 1
        if (-not $exeFound) { throw "msedgewebview2.exe not found inside expanded CAB." }
        $SourceDir = $exeFound.DirectoryName
    } elseif ([string]::IsNullOrWhiteSpace($SourceDir)) {
        $roots = @(
            "${env:ProgramFiles(x86)}\Microsoft\EdgeWebView\Application",
            "$env:ProgramFiles\Microsoft\EdgeWebView\Application",
            "$env:LOCALAPPDATA\Microsoft\EdgeWebView\Application"
        )
        foreach ($r in $roots) {
            if (-not (Test-Path $r)) { continue }
            $cand = Get-ChildItem -Path $r -Directory |
                Where-Object { Test-Path (Join-Path $_.FullName "msedgewebview2.exe") } |
                Sort-Object Name -Descending |
                Select-Object -First 1
            if ($cand) {
                $SourceDir = $cand.FullName
                break
            }
        }
    }

    if ([string]::IsNullOrWhiteSpace($SourceDir) -or -not (Test-Path (Join-Path $SourceDir "msedgewebview2.exe"))) {
        throw "No WebView2 runtime source found. Pass -CabPath <FixedVersion.cab> or -SourceDir <dir>."
    }

    $origMB = Get-DirSizeMB -Path $SourceDir
    Write-Output "[bundle-runtime] Source: $SourceDir ($origMB MB)"

    if (Test-Path $OutDir) {
        Remove-Item -Recurse -Force -Path $OutDir
    }
    New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

    # Edge-only bloat excluded for Artery standalone web browsing
    $excludeDirs = @(
        "ResiliencyLinks",
        "Installer",
        "WidevineCdm",
        "EBWebView",
        "Locales",
        "Trust Protection Lists",
        "AdSelectionAttestationsPreloaded",
        "EdgeWebView_TrustProtectionLists",
        "BHO",
        "VisualElements"
    )
    $excludeFiles = @(
        "onnxruntime.dll",
        "mip_core_gn.dll",
        "oneauth.dll",
        "dual_engine_adapter_x64.dll",
        "optimization_guide_internal.dll",
        "microsoft_shell_integration.dll",
        "telclient.dll",
        "oneds.dll",
        "unified_copilot_telemetry.dll",
        "learning_tools.dll",
        "elevation_service.exe",
        "platform_experiences_helper.exe",
        "notification_helper.exe",
        "identity_helper.exe",
        "msedge_proxy.exe",
        "mspdf.dll"
    )

    Get-ChildItem -Path $SourceDir -Force | ForEach-Object {
        if ($_.PSIsContainer) {
            if ($excludeDirs -contains $_.Name) { return }
            Copy-Item -Recurse -Force -Path $_.FullName -Destination (Join-Path $OutDir $_.Name)
        } else {
            if ($excludeFiles -contains $_.Name) { return }
            Copy-Item -Force -Path $_.FullName -Destination (Join-Path $OutDir $_.Name)
        }
    }

    # Keep only x64 EmbeddedBrowserWebView.dll (required by WebView2Loader.dll; skips 5.65 MB x86)
    $srcEbX64 = Join-Path $SourceDir "EBWebView\x64"
    if (Test-Path $srcEbX64) {
        $dstEbX64 = Join-Path $OutDir "EBWebView\x64"
        New-Item -ItemType Directory -Force -Path $dstEbX64 | Out-Null
        Copy-Item -Recurse -Force -Path (Join-Path $srcEbX64 "*") -Destination $dstEbX64
    }

    # Keep only Spanish & English locales (~4 MB instead of ~135 MB)
    $srcLocales = Join-Path $SourceDir "Locales"
    if (Test-Path $srcLocales) {
        $dstLocales = Join-Path $OutDir "Locales"
        New-Item -ItemType Directory -Force -Path $dstLocales | Out-Null
        foreach ($loc in @("es.pak", "es-419.pak", "en-US.pak", "en-GB.pak")) {
            $locFile = Join-Path $srcLocales $loc
            if (Test-Path $locFile) {
                Copy-Item -Force -Path $locFile -Destination (Join-Path $dstLocales $loc)
            }
        }
    }

    $slimMB = Get-DirSizeMB -Path $OutDir
    $savedMB = [math]::Round(($origMB - $slimMB), 2)
    $savedPct = if ($origMB -gt 0) { [math]::Round((($origMB - $slimMB) / $origMB) * 100.0, 1) } else { 0.0 }
    Write-Output "[bundle-runtime] Staged: $OutDir ($slimMB MB; saved $savedMB MB / -$savedPct%)"
} finally {
    if ($tempExpand -and (Test-Path $tempExpand)) {
        Remove-Item -Recurse -Force -Path $tempExpand -ErrorAction SilentlyContinue
    }
}
