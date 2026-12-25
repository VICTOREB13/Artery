# Impartial, reproducible Artery (standalone runtime) vs Google Chrome vs Microsoft Edge benchmark suite.
# Measures: Disk (incl. dist/runtime/), First Window Ready (ms), RAM Working Set & Private Commit (MB),
# Process-Tree CPU time (ms) & avg % CPU, Storage I/O (Read/Write Ops & MB), Processes & Threads.
# Writes full report + raw samples + per-process breakdown to benchmarks\RESULTS.md.

param(
    [int]$Runs = 3,
    [string]$Url = "https://example.com",
    [int]$ObserveSeconds = 10,
    [string]$OutFile = ""
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($OutFile)) {
    $OutFile = Join-Path $PSScriptRoot "RESULTS.md"
}

$arteryExe = Join-Path $repoRoot "dist\artery.exe"
$arteryDist = Join-Path $repoRoot "dist"
$arteryRuntime = Join-Path $repoRoot "dist\runtime"
if (-not (Test-Path $arteryExe)) {
    throw "Missing $arteryExe — build dist\artery.exe first."
}

function Find-FirstPath {
    param([string[]]$Candidates)
    foreach ($c in $Candidates) {
        if ($c -and (Test-Path $c)) { return $c }
    }
    return $null
}

$chromeExe = Find-FirstPath @(
    "$env:ProgramFiles\Google\Chrome\Application\chrome.exe",
    "${env:ProgramFiles(x86)}\Google\Chrome\Application\chrome.exe",
    "$env:LOCALAPPDATA\Google\Chrome\Application\chrome.exe"
)

$edgeExe = Find-FirstPath @(
    "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe",
    "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe"
)

$cpuCores = [Environment]::ProcessorCount

function Get-DirSizeMB {
    param([string]$Path)
    if (-not (Test-Path $Path)) { return 0.0 }
    $bytes = (Get-ChildItem -Path $Path -Recurse -File -Force -ErrorAction SilentlyContinue |
        Measure-Object -Property Length -Sum).Sum
    if ($null -eq $bytes) { $bytes = 0 }
    return [math]::Round(($bytes / 1MB), 2)
}

function Get-TreeSnapshot {
    param([int]$RootPid)
    $all = Get-CimInstance Win32_Process -ErrorAction SilentlyContinue |
        Select-Object ProcessId, ParentProcessId, Name, ThreadCount, WorkingSetSize, PrivatePageCount,
                      KernelModeTime, UserModeTime, ReadOperationCount, WriteOperationCount,
                      ReadTransferCount, WriteTransferCount, CommandLine
    $empty = [PSCustomObject]@{
        Procs = 0; Threads = 0; WsMB = 0.0; PrivMB = 0.0; CpuMs = 0.0
        ReadOps = [int64]0; WriteOps = [int64]0; ReadMB = 0.0; WriteMB = 0.0
        Rows = @()
    }
    if (-not $all) { return $empty }

    $byParent = @{}
    $byId = @{}
    foreach ($p in $all) {
        $byId[[int]$p.ProcessId] = $p
        $pp = [int]$p.ParentProcessId
        if (-not $byParent.ContainsKey($pp)) { $byParent[$pp] = New-Object System.Collections.Generic.List[int] }
        $byParent[$pp].Add([int]$p.ProcessId)
    }

    $visited = New-Object System.Collections.Generic.HashSet[int]
    $queue = New-Object System.Collections.Generic.Queue[int]
    $queue.Enqueue($RootPid) | Out-Null

    $wsBytes = [int64]0; $privBytes = [int64]0; $cpu100ns = [int64]0
    $threads = 0; $rOps = [int64]0; $wOps = [int64]0; $rBytes = [int64]0; $wBytes = [int64]0
    $rows = New-Object System.Collections.Generic.List[object]

    while ($queue.Count -gt 0) {
        $curr = $queue.Dequeue()
        if (-not $visited.Add($curr)) { continue }
        if ($byId.ContainsKey($curr)) {
            $pr = $byId[$curr]
            $wsBytes += [int64]$pr.WorkingSetSize
            $privBytes += [int64]$pr.PrivatePageCount
            $cpu100ns += ([int64]$pr.KernelModeTime + [int64]$pr.UserModeTime)
            $threads += [int]$pr.ThreadCount
            $rOps += [int64]$pr.ReadOperationCount
            $wOps += [int64]$pr.WriteOperationCount
            $rBytes += [int64]$pr.ReadTransferCount
            $wBytes += [int64]$pr.WriteTransferCount

            $tm = [regex]::Match([string]$pr.CommandLine, "--type=([^\s]+)")
            $um = [regex]::Match([string]$pr.CommandLine, "--utility-sub-type=([^\s]+)")
            $role = if ($tm.Success) {
                $tm.Groups[1].Value + $(if ($um.Success) { " ($($um.Groups[1].Value))" } else { "" })
            } elseif ($pr.Name -eq "artery.exe") {
                "Host GPU (Blood)"
            } else {
                "Browser Main"
            }
            $rows.Add([PSCustomObject]@{
                Name = $pr.Name
                Role = $role
                WsMB = [math]::Round($pr.WorkingSetSize / 1MB, 2)
                PrivMB = [math]::Round($pr.PrivatePageCount / 1MB, 2)
                CpuMs = [math]::Round((([int64]$pr.KernelModeTime + [int64]$pr.UserModeTime) / 10000.0), 1)
                ReadMB = [math]::Round($pr.ReadTransferCount / 1MB, 2)
                Threads = [int]$pr.ThreadCount
            })
        }
        if ($byParent.ContainsKey($curr)) {
            foreach ($child in $byParent[$curr]) {
                if (-not $visited.Contains($child)) { $queue.Enqueue($child) | Out-Null }
            }
        }
    }

    return [PSCustomObject]@{
        Procs = $rows.Count
        Threads = $threads
        WsMB = [math]::Round($wsBytes / 1MB, 2)
        PrivMB = [math]::Round($privBytes / 1MB, 2)
        CpuMs = [math]::Round($cpu100ns / 10000.0, 1)
        ReadOps = $rOps
        WriteOps = $wOps
        ReadMB = [math]::Round($rBytes / 1MB, 2)
        WriteMB = [math]::Round($wBytes / 1MB, 2)
        Rows = $rows
    }
}

function Stop-ProcessTree {
    param([int]$RootPid)
    & taskkill.exe /PID $RootPid /T /F 2>$null | Out-Null
}

function Get-Median {
    param([double[]]$Values)
    if (-not $Values -or $Values.Count -eq 0) { return 0.0 }
    $sorted = $Values | Sort-Object
    $n = $sorted.Count
    if ($n % 2 -eq 1) { return [math]::Round($sorted[[int][math]::Floor($n / 2)], 2) }
    return [math]::Round((($sorted[$n / 2 - 1] + $sorted[$n / 2]) / 2.0), 2)
}

function Measure-Scenario {
    param(
        [string]$BrowserName,
        [string]$Version,
        [string]$ExePath,
        [double]$DiskMB,
        [string]$Scenario,
        [string]$TargetUrl,
        [bool]$IsArtery,
        [int]$Count,
        [int]$ObserveSec
    )

    $firstWinList = @()
    $wsList = @(); $privList = @()
    $cpuList = @(); $cpuPctList = @()
    $rOpsList = @(); $wOpsList = @()
    $rMbList = @(); $wMbList = @()
    $procsList = @(); $threadsList = @()
    $sampleRows = @()

    for ($i = 1; $i -le $Count; $i++) {
        $profile = $null
        if ($IsArtery) {
            $argsList = if ([string]::IsNullOrEmpty($TargetUrl)) { @("--fresh") } else { @("--fresh", "--url", $TargetUrl) }
        } else {
            $profile = Join-Path $env:TEMP ("artery-bench-" + $BrowserName.ToLower().Replace(" ", "-") + "-" + [guid]::NewGuid().ToString("N"))
            New-Item -ItemType Directory -Force -Path $profile | Out-Null
            $page = if ([string]::IsNullOrEmpty($TargetUrl)) { "about:blank" } else { $TargetUrl }
            $argsList = @("--user-data-dir=$profile", "--no-first-run", "--no-default-browser-check", "--disable-extensions", "--new-window", $page)
        }

        $sw = [System.Diagnostics.Stopwatch]::StartNew()
        $proc = Start-Process -FilePath $ExePath -ArgumentList $argsList -PassThru
        try {
            while ($sw.ElapsedMilliseconds -lt 15000) {
                $proc.Refresh()
                if ($proc.MainWindowHandle -ne [IntPtr]::Zero) { break }
                Start-Sleep -Milliseconds 20
            }
            $sw.Stop()
            $firstWinList += [double]$sw.ElapsedMilliseconds

            Start-Sleep -Seconds $ObserveSec
            if (-not $proc.HasExited) {
                $snap = Get-TreeSnapshot -RootPid $proc.Id
                $wsList += [double]$snap.WsMB
                $privList += [double]$snap.PrivMB
                $cpuList += [double]$snap.CpuMs
                $avgPct = [math]::Round(($snap.CpuMs / ($ObserveSec * 1000.0 * $cpuCores)) * 100.0, 2)
                $cpuPctList += [double]$avgPct
                $rOpsList += [double]$snap.ReadOps
                $wOpsList += [double]$snap.WriteOps
                $rMbList += [double]$snap.ReadMB
                $wMbList += [double]$snap.WriteMB
                $procsList += [double]$snap.Procs
                $threadsList += [double]$snap.Threads
                if ($i -eq $Count) { $sampleRows = $snap.Rows }
            }
        } finally {
            if (-not $proc.HasExited) { Stop-ProcessTree -RootPid $proc.Id }
            Start-Sleep -Milliseconds 800
            if ($profile) { Remove-Item -Recurse -Force -Path $profile -ErrorAction SilentlyContinue }
        }
    }

    return [PSCustomObject]@{
        Scenario = $Scenario
        Browser = $BrowserName
        Version = $Version
        Status = "Medido"
        DiskMB = $DiskMB
        FirstWinMs = Get-Median $firstWinList
        WsMB = Get-Median $wsList
        PrivMB = Get-Median $privList
        CpuMs = Get-Median $cpuList
        CpuPct = Get-Median $cpuPctList
        ReadOps = Get-Median $rOpsList
        ReadMB = Get-Median $rMbList
        WriteOps = Get-Median $wOpsList
        WriteMB = Get-Median $wMbList
        Procs = Get-Median $procsList
        Threads = Get-Median $threadsList
        Breakdown = $sampleRows
    }
}

$arteryDiskMB = Get-DirSizeMB -Path $arteryDist
$arteryRtMB = Get-DirSizeMB -Path $arteryRuntime
$arteryAppMB = [math]::Round(($arteryDiskMB - $arteryRtMB), 2)
$chromeDiskMB = if ($chromeExe) { Get-DirSizeMB -Path (Split-Path -Parent $chromeExe) } else { 0.0 }
$chromeVer = if ($chromeExe) { (Get-Item $chromeExe).VersionInfo.ProductVersion } else { "N/A" }
$edgeDiskMB = if ($edgeExe) { Get-DirSizeMB -Path (Split-Path -Parent $edgeExe) } else { 0.0 }
$edgeVer = if ($edgeExe) { (Get-Item $edgeExe).VersionInfo.ProductVersion } else { "N/A" }

$allResults = New-Object System.Collections.Generic.List[object]

$scenarios = @(
    @{ Name = "StartPage / Reposo"; Url = "" },
    @{ Name = "Navegación Web ($Url)"; Url = $Url }
)

foreach ($sc in $scenarios) {
    Write-Output "=== [$($sc.Name)] Artery v0.3.2 (Standalone: $($arteryRtMB) MB runtime) ==="
    $allResults.Add((Measure-Scenario -BrowserName "Artery" -Version "v0.3.2" -ExePath $arteryExe -DiskMB $arteryDiskMB -Scenario $sc.Name -TargetUrl $sc.Url -IsArtery $true -Count $Runs -ObserveSec $ObserveSeconds))

    if ($chromeExe) {
        Write-Output "=== [$($sc.Name)] Google Chrome $chromeVer ==="
        $allResults.Add((Measure-Scenario -BrowserName "Google Chrome" -Version $chromeVer -ExePath $chromeExe -DiskMB $chromeDiskMB -Scenario $sc.Name -TargetUrl $sc.Url -IsArtery $false -Count $Runs -ObserveSec $ObserveSeconds))
    }
    if ($edgeExe) {
        Write-Output "=== [$($sc.Name)] Microsoft Edge $edgeVer ==="
        $allResults.Add((Measure-Scenario -BrowserName "Microsoft Edge" -Version $edgeVer -ExePath $edgeExe -DiskMB $edgeDiskMB -Scenario $sc.Name -TargetUrl $sc.Url -IsArtery $false -Count $Runs -ObserveSec $ObserveSeconds))
    }
}

$osInfo = Get-CimInstance Win32_OperatingSystem
$cpuInfo = Get-CimInstance Win32_Processor | Select-Object -First 1
$ramGB = [math]::Round(($osInfo.TotalVisibleMemorySize / 1MB), 1)
$stamp = Get-Date -Format "yyyy-MM-dd HH:mm"

$lines = New-Object System.Collections.Generic.List[string]
$lines.Add("# Benchmarks Imparciales: Artery v0.3.2 (Autocontenido) vs. Chrome vs. Edge")
$lines.Add("")
$lines.Add("Mediciones reproducibles ejecutadas en Windows con ``benchmarks/run-benchmarks.ps1``.")
$lines.Add("")
$lines.Add("- **Fecha:** $stamp")
$lines.Add("- **SO:** $($osInfo.Caption) ($($osInfo.Version))")
$lines.Add("- **CPU / Hilos lógicos / RAM:** $($cpuInfo.Name.Trim()) / $cpuCores hilos / $ramGB GB RAM")
$lines.Add("- **Repeticiones:** $Runs por escenario (mediana) · Ventana de observación: ${ObserveSeconds}s")
$lines.Add("- **Artery en disco (autocontenido):** **$arteryDiskMB MB** (app propia ``$arteryAppMB MB`` + ``dist/runtime/`` Chromium adelgazado ``$arteryRtMB MB``)")
$lines.Add("- **Google Chrome en disco:** **$chromeDiskMB MB** ($chromeVer)")
if ($edgeExe) {
    $lines.Add("- **Microsoft Edge en disco:** **$edgeDiskMB MB** ($edgeVer)")
} else {
    $lines.Add("- **Microsoft Edge:** No instalado en este host")
}
$lines.Add("")

foreach ($sc in $scenarios) {
    $lines.Add("## Escenario: $($sc.Name)")
    $lines.Add("")
    $lines.Add("| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU Total (ms) | CPU % prom. | Read Ops | Read (MB) | Write Ops | Write (MB) | Procesos | Hilos |")
    $lines.Add("| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    foreach ($r in ($allResults | Where-Object { $_.Scenario -eq $sc.Name })) {
        $lines.Add("| $($r.Browser) ($($r.Version)) | $($r.DiskMB) | $($r.FirstWinMs) | $($r.WsMB) | $($r.PrivMB) | $($r.CpuMs) | $($r.CpuPct)% | $($r.ReadOps) | $($r.ReadMB) | $($r.WriteOps) | $($r.WriteMB) | $($r.Procs) | $($r.Threads) |")
    }
    $lines.Add("")
}

$lines.Add("## Desglose por proceso (última muestra — Navegación Web)")
$lines.Add("")
foreach ($r in ($allResults | Where-Object { $_.Scenario -eq "Navegación Web ($Url)" })) {
    $lines.Add("### $($r.Browser) ($($r.Version))")
    $lines.Add("")
    $lines.Add("| Proceso | Rol | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | Read (MB) | Hilos |")
    $lines.Add("| :--- | :--- | ---: | ---: | ---: | ---: | ---: |")
    foreach ($row in $r.Breakdown) {
        $lines.Add("| $($row.Name) | $($row.Role) | $($row.WsMB) | $($row.PrivMB) | $($row.CpuMs) | $($row.ReadMB) | $($row.Threads) |")
    }
    $lines.Add("")
}

$webArt = $allResults | Where-Object { $_.Scenario -eq "Navegación Web ($Url)" -and $_.Browser -eq "Artery" } | Select-Object -First 1
if ($webArt) {
    $dWs = [math]::Round(($webArt.WsMB - 429.29), 2)
    $dPriv = [math]::Round(($webArt.PrivMB - 264.09), 2)
    $lines.Add("## Evolución Artery v0.3.1 → v0.3.2 (Navegación Web ``$Url``)")
    $lines.Add("")
    $lines.Add("| Métrica | v0.3.1 (sistema) | v0.3.2 (autocontenido + Eco) | Delta |")
    $lines.Add("| :--- | ---: | ---: | ---: |")
    $lines.Add("| RAM Working Set (MB) | 429.29 | $($webArt.WsMB) | $dWs MB |")
    $lines.Add("| RAM Private Commit (MB) | 264.09 | $($webArt.PrivMB) | $dPriv MB |")
    $lines.Add("| Procesos | 8 | $($webArt.Procs) | $([math]::Round($webArt.Procs - 8, 1)) |")
    $lines.Add("| Disco total (MB) | 10.55 *(sin runtime)* | $($webArt.DiskMB) *(con runtime)* | Independiente |")
    $lines.Add("")
}

$lines.Add("## Metodología")
$lines.Add("")
$lines.Add("- **Comparación justa (apples-to-apples):**")
$lines.Add("  - **1.ª Ventana (ms):** tiempo desde ``Start-Process`` hasta ``MainWindowHandle != 0`` idéntico para todos los navegadores.")
$lines.Add("  - **Disco (MB):** Artery incluye **todo** ``dist/`` con su propio Chromium autocontenido ``dist/runtime/`` (adelgazado sin bloat de Edge ni 164 locales extra).")
$lines.Add("  - **CPU Total (ms):** suma de ``KernelModeTime + UserModeTime`` de todo el árbol de procesos tras ${ObserveSeconds}s; **CPU % prom.** normalizado por ``$cpuCores`` hilos lógicos.")
$lines.Add("  - **I/O de almacenamiento:** contadores nativos ``Win32_Process`` (``ReadOperationCount``, ``ReadTransferCount``, ``WriteOperationCount``, ``WriteTransferCount``) sumados en todo el árbol.")
$lines.Add("")
$lines.Add("## Cómo reproducir")
$lines.Add("")
$lines.Add('```powershell')
$lines.Add('powershell -NoProfile -ExecutionPolicy Bypass -File scripts\bundle-runtime.ps1')
$lines.Add('powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -Runs 3 -Url "https://example.com" -ObserveSeconds 10')
$lines.Add('```')

Set-Content -Path $OutFile -Value ($lines -join "`n") -Encoding UTF8
Write-Output "=== SAVED $OutFile ==="
$allResults | Format-Table Scenario, Browser, DiskMB, FirstWinMs, WsMB, PrivMB, CpuMs, CpuPct, ReadOps, ReadMB, Procs, Threads -AutoSize
