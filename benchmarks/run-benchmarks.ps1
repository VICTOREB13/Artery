# Impartial, reproducible multi-tab benchmark suite for Artery (WebView2 / CEF) vs Google Chrome vs Microsoft Edge.
# Scenarios: StartPage (0 tabs), 1 tab, 5 tabs, 10 tabs.
# Measures: Disk (incl. standalone runtime), First Window Ready (ms), RAM WS & Private Commit (MB),
# Process-Tree CPU (ms & avg %), Storage I/O (Read/Write Ops & MB), Processes & Threads.

param(
    [int]$Runs = 2,
    [int]$ObserveSeconds = 12,
    [ValidateSet("webview2", "cef", "both")]
    [string]$ArteryMode = "webview2",
    [string]$OutFile = "",
    [string]$Title = "Benchmarks Imparciales 3-Vías: Artery v0.6.0 (CEF Minimal vs WebView2) vs. Chrome"
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($OutFile)) {
    $OutFile = Join-Path $PSScriptRoot "RESULTS.md"
}

$arteryExe = Join-Path $repoRoot "dist\artery.exe"
if (-not (Test-Path $arteryExe)) {
    throw "Missing $arteryExe — build dist\artery.exe first."
}

function Find-FirstPath {
    param([string[]]$Candidates)
    foreach ($c in $Candidates) { if ($c -and (Test-Path $c)) { return $c } }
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

$appCoreMB = [math]::Round(
    (Get-DirSizeMB (Join-Path $repoRoot "dist\assets")) +
    (Get-DirSizeMB (Join-Path $repoRoot "dist\scripts")) +
    ((Get-Item $arteryExe).Length / 1MB) +
    $(if (Test-Path (Join-Path $repoRoot "dist\WebView2Loader.dll")) { (Get-Item (Join-Path $repoRoot "dist\WebView2Loader.dll")).Length / 1MB } else { 0 }),
    2
)
$wv2RtMB = Get-DirSizeMB (Join-Path $repoRoot "dist\runtime")
$cefRtMB = Get-DirSizeMB (Join-Path $repoRoot "dist\cef")
$chromeDiskMB = if ($chromeExe) { Get-DirSizeMB (Split-Path -Parent $chromeExe) } else { 0.0 }
$chromeVer = if ($chromeExe) { (Get-Item $chromeExe).VersionInfo.ProductVersion } else { "N/A" }
$edgeDiskMB = if ($edgeExe) { Get-DirSizeMB (Split-Path -Parent $edgeExe) } else { 0.0 }
$edgeVer = if ($edgeExe) { (Get-Item $edgeExe).VersionInfo.ProductVersion } else { "N/A" }

function Get-TreeSnapshot {
    param([int]$RootPid)
    $all = Get-CimInstance Win32_Process -ErrorAction SilentlyContinue |
        Select-Object ProcessId, ParentProcessId, Name, ThreadCount, WorkingSetSize, PrivatePageCount,
                      KernelModeTime, UserModeTime, ReadOperationCount, WriteOperationCount,
                      ReadTransferCount, WriteTransferCount
    if (-not $all) {
        return [PSCustomObject]@{ Procs=0; Threads=0; WsMB=0; PrivMB=0; CpuMs=0; ReadOps=0; WriteOps=0; ReadMB=0; WriteMB=0 }
    }
    $byParent = @{}; $byId = @{}
    foreach ($p in $all) {
        $byId[[int]$p.ProcessId] = $p
        $pp = [int]$p.ParentProcessId
        if (-not $byParent.ContainsKey($pp)) { $byParent[$pp] = New-Object System.Collections.Generic.List[int] }
        $byParent[$pp].Add([int]$p.ProcessId)
    }
    $visited = New-Object System.Collections.Generic.HashSet[int]
    $q = New-Object System.Collections.Generic.Queue[int]
    $q.Enqueue($RootPid) | Out-Null
    $ws = [int64]0; $priv = [int64]0; $cpu = [int64]0; $thr = 0
    $rO = [int64]0; $wO = [int64]0; $rB = [int64]0; $wB = [int64]0; $procs = 0
    while ($q.Count -gt 0) {
        $c = $q.Dequeue()
        if (-not $visited.Add($c)) { continue }
        if ($byId.ContainsKey($c)) {
            $pr = $byId[$c]
            $procs++
            $ws += [int64]$pr.WorkingSetSize
            $priv += [int64]$pr.PrivatePageCount
            $cpu += ([int64]$pr.KernelModeTime + [int64]$pr.UserModeTime)
            $thr += [int]$pr.ThreadCount
            $rO += [int64]$pr.ReadOperationCount
            $wO += [int64]$pr.WriteOperationCount
            $rB += [int64]$pr.ReadTransferCount
            $wB += [int64]$pr.WriteTransferCount
        }
        if ($byParent.ContainsKey($c)) {
            foreach ($ch in $byParent[$c]) { if (-not $visited.Contains($ch)) { $q.Enqueue($ch) | Out-Null } }
        }
    }
    return [PSCustomObject]@{
        Procs = $procs; Threads = $thr
        WsMB = [math]::Round($ws / 1MB, 2); PrivMB = [math]::Round($priv / 1MB, 2)
        CpuMs = [math]::Round($cpu / 10000.0, 1)
        ReadOps = $rO; WriteOps = $wO
        ReadMB = [math]::Round($rB / 1MB, 2); WriteMB = [math]::Round($wB / 1MB, 2)
    }
}

function Stop-ProcessTree {
    param([int]$RootPid)
    $prev = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    try {
        cmd /c "taskkill /PID $RootPid /T /F >nul 2>&1" | Out-Null
    } finally {
        $ErrorActionPreference = $prev
    }
}

function Get-Median {
    param([double[]]$Values)
    if (-not $Values -or $Values.Count -eq 0) { return 0.0 }
    $s = $Values | Sort-Object; $n = $s.Count
    if ($n % 2 -eq 1) { return [math]::Round($s[[int][math]::Floor($n / 2)], 2) }
    return [math]::Round((($s[$n / 2 - 1] + $s[$n / 2]) / 2.0), 2)
}

function Measure-RunSet {
    param(
        [string]$Scenario, [string]$Label, [string]$ExePath, [double]$DiskMB,
        [string[]]$Urls, [string]$Kind, [int]$Count, [int]$ObserveSec
    )
    $fw = @(); $ws = @(); $priv = @(); $cpu = @(); $cpuP = @()
    $rO = @(); $rM = @(); $wO = @(); $wM = @(); $pr = @(); $th = @()

    for ($i = 1; $i -le $Count; $i++) {
        $profile = $null
        if ($Kind -eq "artery-wv2" -or $Kind -eq "artery-cef") {
            $argsList = @("--fresh")
            if ($ArteryMode -eq "both" -or $Kind -eq "artery-cef") {
                $eng = if ($Kind -eq "artery-cef") { "cef" } else { "webview2" }
                $argsList += @("--engine", $eng)
            }
            if ($Urls.Count -eq 1) {
                $argsList += @("--url", $Urls[0])
            } elseif ($Urls.Count -gt 1) {
                $argsList += @("--multi-tab", ($Urls -join ","))
            }
        } else {
            $profile = Join-Path $env:TEMP ("artery-bench-" + $Kind + "-" + [guid]::NewGuid().ToString("N"))
            New-Item -ItemType Directory -Force -Path $profile | Out-Null
            $argsList = @("--user-data-dir=$profile", "--no-first-run", "--no-default-browser-check", "--disable-extensions", "--new-window")
            if ($Urls.Count -eq 0) { $argsList += "about:blank" } else { $argsList += $Urls }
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
            $fw += [double]$sw.ElapsedMilliseconds
            Start-Sleep -Seconds $ObserveSec
            if (-not $proc.HasExited) {
                $snap = Get-TreeSnapshot -RootPid $proc.Id
                $ws += [double]$snap.WsMB; $priv += [double]$snap.PrivMB
                $cpu += [double]$snap.CpuMs
                $cpuP += [double][math]::Round(($snap.CpuMs / ($ObserveSec * 1000.0 * $cpuCores)) * 100.0, 2)
                $rO += [double]$snap.ReadOps; $rM += [double]$snap.ReadMB
                $wO += [double]$snap.WriteOps; $wM += [double]$snap.WriteMB
                $pr += [double]$snap.Procs; $th += [double]$snap.Threads
            }
        } finally {
            if (-not $proc.HasExited) { Stop-ProcessTree -RootPid $proc.Id }
            Start-Sleep -Milliseconds 900
            if ($profile) { Remove-Item -Recurse -Force -Path $profile -ErrorAction SilentlyContinue }
        }
    }

    return [PSCustomObject]@{
        Scenario = $Scenario; Browser = $Label; DiskMB = $DiskMB
        FirstWinMs = Get-Median $fw; WsMB = Get-Median $ws; PrivMB = Get-Median $priv
        CpuMs = Get-Median $cpu; CpuPct = Get-Median $cpuP
        ReadOps = Get-Median $rO; ReadMB = Get-Median $rM
        WriteOps = Get-Median $wO; WriteMB = Get-Median $wM
        Procs = Get-Median $pr; Threads = Get-Median $th
    }
}

$urls5 = @(
    "https://example.com",
    "https://blood-lang.org",
    "https://en.wikipedia.org/wiki/Web_browser",
    "https://news.ycombinator.com",
    "https://github.com/anomalyco/blood"
)
$urls10 = $urls5 + @(
    "https://www.rust-lang.org",
    "https://developer.mozilla.org/en-US/",
    "https://httpbin.org/html",
    "https://www.sqlite.org/index.html",
    "https://www.python.org"
)

$scenarios = @(
    @{ Name = "StartPage (0 pestañas)"; Urls = @() },
    @{ Name = "1 pestaña (example.com)"; Urls = @("https://example.com") },
    @{ Name = "5 pestañas (realistas)"; Urls = $urls5 },
    @{ Name = "10 pestañas (estrés multi-tab)"; Urls = $urls10 }
)

$results = New-Object System.Collections.Generic.List[object]

foreach ($sc in $scenarios) {
    if ($ArteryMode -eq "cef" -or $ArteryMode -eq "both") {
        $cefDisk = [math]::Round(($appCoreMB + $cefRtMB), 2)
        Write-Output "=== [$($sc.Name)] Artery CEF Minimal ($cefDisk MB) ==="
        $results.Add((Measure-RunSet -Scenario $sc.Name -Label "Artery (CEF Minimal)" -ExePath $arteryExe -DiskMB $cefDisk -Urls $sc.Urls -Kind "artery-cef" -Count $Runs -ObserveSec $ObserveSeconds))
    }
    if ($ArteryMode -eq "webview2" -or $ArteryMode -eq "both") {
        $wv2Disk = [math]::Round(($appCoreMB + $wv2RtMB), 2)
        Write-Output "=== [$($sc.Name)] Artery WebView2 ($wv2Disk MB) ==="
        $results.Add((Measure-RunSet -Scenario $sc.Name -Label "Artery (WebView2)" -ExePath $arteryExe -DiskMB $wv2Disk -Urls $sc.Urls -Kind "artery-wv2" -Count $Runs -ObserveSec $ObserveSeconds))
    }
    if ($chromeExe) {
        Write-Output "=== [$($sc.Name)] Google Chrome $chromeVer ($chromeDiskMB MB) ==="
        $results.Add((Measure-RunSet -Scenario $sc.Name -Label "Google Chrome ($chromeVer)" -ExePath $chromeExe -DiskMB $chromeDiskMB -Urls $sc.Urls -Kind "chrome" -Count $Runs -ObserveSec $ObserveSeconds))
    }
    if ($edgeExe) {
        Write-Output "=== [$($sc.Name)] Microsoft Edge $edgeVer ($edgeDiskMB MB) ==="
        $results.Add((Measure-RunSet -Scenario $sc.Name -Label "Microsoft Edge ($edgeVer)" -ExePath $edgeExe -DiskMB $edgeDiskMB -Urls $sc.Urls -Kind "edge" -Count $Runs -ObserveSec $ObserveSeconds))
    }
}

$osInfo = Get-CimInstance Win32_OperatingSystem
$cpuInfo = Get-CimInstance Win32_Processor | Select-Object -First 1
$ramGB = [math]::Round(($osInfo.TotalVisibleMemorySize / 1MB), 1)
$stamp = Get-Date -Format "yyyy-MM-dd HH:mm"

$lines = New-Object System.Collections.Generic.List[string]
$lines.Add("# $Title")
$lines.Add("")
$lines.Add("Mediciones reproducibles ejecutadas en Windows con ``benchmarks/run-benchmarks.ps1``.")
$lines.Add("")
$lines.Add("- **Fecha:** $stamp")
$lines.Add("- **SO:** $($osInfo.Caption) ($($osInfo.Version))")
$lines.Add("- **CPU / Hilos lógicos / RAM:** $($cpuInfo.Name.Trim()) / $cpuCores hilos / $ramGB GB RAM")
$lines.Add("- **Repeticiones:** $Runs por escenario (mediana) · Ventana de observación: ${ObserveSeconds}s")
$lines.Add("- **App base Artery (sin motor):** ``$appCoreMB MB`` (``artery.exe`` + ``assets/`` + ``scripts/`` + loader)")
if ($wv2RtMB -gt 0) { $lines.Add("- **Runtime WebView2 autocontenido (``dist/runtime/``):** ``$wv2RtMB MB`` (total: ``$([math]::Round($appCoreMB + $wv2RtMB, 2)) MB``)") }
if ($cefRtMB -gt 0) { $lines.Add("- **Runtime CEF Minimal (``dist/cef/``):** ``$cefRtMB MB`` (total: ``$([math]::Round($appCoreMB + $cefRtMB, 2)) MB``)") }
if ($chromeExe) { $lines.Add("- **Google Chrome en disco:** ``$chromeDiskMB MB`` ($chromeVer)") }
if (-not $edgeExe) { $lines.Add("- **Microsoft Edge:** No instalado en este host") }
$lines.Add("")

foreach ($sc in $scenarios) {
    $lines.Add("## $($sc.Name)")
    $lines.Add("")
    $lines.Add("| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |")
    $lines.Add("| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    foreach ($r in ($results | Where-Object { $_.Scenario -eq $sc.Name })) {
        $lines.Add("| $($r.Browser) | $($r.DiskMB) | $($r.FirstWinMs) | $($r.WsMB) | $($r.PrivMB) | $($r.CpuMs) | $($r.CpuPct)% | $($r.ReadOps) / $($r.ReadMB) MB | $($r.WriteOps) / $($r.WriteMB) MB | $($r.Procs) / $($r.Threads) |")
    }
    $lines.Add("")
}

$lines.Add("## Metodología")
$lines.Add("")
$lines.Add("- **Comparación justa (apples-to-apples):** cada navegador arranca con perfil limpio (``--fresh`` / ``--user-data-dir`` temporal), mide **1.ª Ventana** hasta ``MainWindowHandle != 0``, espera **${ObserveSeconds}s** (suficiente para activar la **Hibernación Fase 2 a ``0 MB``** de Artery en segundo plano) y suma ``WorkingSetSize``, ``PrivatePageCount``, ``CPU``, **I/O de almacenamiento** e **hilos** de todo el árbol de procesos.")
$lines.Add("- **Disco (MB):** cuenta el paquete **100% autocontenido** de cada motor (``dist/runtime/`` o ``dist/cef/``) frente al directorio de instalación de Chrome.")
$lines.Add("")
$lines.Add("## Cómo reproducir")
$lines.Add("")
$lines.Add('```powershell')
$lines.Add('powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -ArteryMode webview2 -Runs 2 -ObserveSeconds 15')
$lines.Add('powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -ArteryMode both -Runs 2 -ObserveSeconds 15')
$lines.Add('```')

Set-Content -Path $OutFile -Value ($lines -join "`n") -Encoding UTF8
Write-Output "=== SAVED $OutFile ==="
$results | Format-Table Scenario, Browser, DiskMB, FirstWinMs, WsMB, PrivMB, CpuMs, CpuPct, Procs, Threads -AutoSize
