# Reproducible Artery vs Google Chrome vs Microsoft Edge benchmark harness (Windows).
# Measures Disk Footprint (MB), Cold Start to ready (ms), and Total Process Tree Working Set RAM (MB)
# across isolated temporary profiles. Writes results to benchmarks\RESULTS.md.

param(
    [int]$Runs = 3,
    [string]$Url = "https://example.com",
    [int]$SettleSeconds = 4,
    [string]$OutFile = ""
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($OutFile)) {
    $OutFile = Join-Path $PSScriptRoot "RESULTS.md"
}

$arteryExe = Join-Path $repoRoot "dist\artery.exe"
$arteryDist = Join-Path $repoRoot "dist"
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

function Get-DirSizeMB {
    param([string]$Path)
    if (-not (Test-Path $Path)) { return 0.0 }
    $bytes = (Get-ChildItem -Path $Path -Recurse -File -Force -ErrorAction SilentlyContinue |
        Measure-Object -Property Length -Sum).Sum
    if ($null -eq $bytes) { $bytes = 0 }
    return [math]::Round(($bytes / 1MB), 2)
}

function Get-TreeWorkingSetMB {
    param([int]$RootPid)
    $all = Get-CimInstance Win32_Process -ErrorAction SilentlyContinue |
        Select-Object ProcessId, ParentProcessId, WorkingSetSize
    if (-not $all) { return 0.0 }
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
    $totalBytes = [int64]0
    while ($queue.Count -gt 0) {
        $curr = $queue.Dequeue()
        if (-not $visited.Add($curr)) { continue }
        if ($byId.ContainsKey($curr)) {
            $totalBytes += [int64]$byId[$curr].WorkingSetSize
        }
        if ($byParent.ContainsKey($curr)) {
            foreach ($child in $byParent[$curr]) {
                if (-not $visited.Contains($child)) { $queue.Enqueue($child) | Out-Null }
            }
        }
    }
    return [math]::Round(($totalBytes / 1MB), 2)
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
    if ($n % 2 -eq 1) {
        return [math]::Round($sorted[[int][math]::Floor($n / 2)], 2)
    }
    return [math]::Round((($sorted[$n / 2 - 1] + $sorted[$n / 2]) / 2.0), 2)
}

function Measure-Artery {
    param([string]$ExePath, [string]$DistDir, [string]$TargetUrl, [int]$Count, [int]$Settle)
    $diskMB = Get-DirSizeMB -Path $DistDir
    $coldMs = @()
    $ramMB = @()

    for ($i = 1; $i -le $Count; $i++) {
        $sw = [System.Diagnostics.Stopwatch]::StartNew()
        $proc = Start-Process -FilePath $ExePath -ArgumentList @("--smoke-test", $TargetUrl) -PassThru -WindowStyle Hidden
        $proc.WaitForExit(30000) | Out-Null
        $sw.Stop()
        $coldMs += [double]$sw.ElapsedMilliseconds
    }

    for ($i = 1; $i -le $Count; $i++) {
        $proc = Start-Process -FilePath $ExePath -ArgumentList @("--url", $TargetUrl) -PassThru
        try {
            Start-Sleep -Seconds $Settle
            if (-not $proc.HasExited) {
                $ramMB += (Get-TreeWorkingSetMB -RootPid $proc.Id)
            }
        } finally {
            if (-not $proc.HasExited) { Stop-ProcessTree -RootPid $proc.Id }
            Start-Sleep -Milliseconds 600
        }
    }

    $ver = "v0.3.1"
    return [PSCustomObject]@{
        Browser = "Artery"
        Version = $ver
        Status = "Medido"
        DiskMB = $diskMB
        ColdStartMs = Get-Median $coldMs
        RamMB = Get-Median $ramMB
        RawCold = ($coldMs -join ", ")
        RawRam = ($ramMB -join ", ")
        Note = "Incluye motor bsqlite embebido y assets Allo/VE; reutiliza WebView2 Runtime del SO."
    }
}

function Measure-ChromiumBrowser {
    param([string]$Name, [string]$ExePath, [string]$TargetUrl, [int]$Count, [int]$Settle)
    $installDir = Split-Path -Parent $ExePath
    $diskMB = Get-DirSizeMB -Path $installDir
    $ver = (Get-Item $ExePath).VersionInfo.ProductVersion
    $coldMs = @()
    $ramMB = @()

    for ($i = 1; $i -le $Count; $i++) {
        $profile = Join-Path $env:TEMP ("artery-bench-" + $Name.ToLower().Replace(" ", "-") + "-" + [guid]::NewGuid().ToString("N"))
        New-Item -ItemType Directory -Force -Path $profile | Out-Null
        $argsList = @(
            "--user-data-dir=$profile",
            "--no-first-run",
            "--no-default-browser-check",
            "--disable-extensions",
            "--new-window",
            $TargetUrl
        )
        $sw = [System.Diagnostics.Stopwatch]::StartNew()
        $proc = Start-Process -FilePath $ExePath -ArgumentList $argsList -PassThru
        try {
            while ($sw.ElapsedMilliseconds -lt 15000) {
                $proc.Refresh()
                if ($proc.MainWindowHandle -ne [IntPtr]::Zero) { break }
                Start-Sleep -Milliseconds 25
            }
            $sw.Stop()
            $coldMs += [double]$sw.ElapsedMilliseconds

            Start-Sleep -Seconds $Settle
            if (-not $proc.HasExited) {
                $ramMB += (Get-TreeWorkingSetMB -RootPid $proc.Id)
            }
        } finally {
            if (-not $proc.HasExited) { Stop-ProcessTree -RootPid $proc.Id }
            Start-Sleep -Milliseconds 800
            Remove-Item -Recurse -Force -Path $profile -ErrorAction SilentlyContinue
        }
    }

    return [PSCustomObject]@{
        Browser = $Name
        Version = $ver
        Status = "Medido"
        DiskMB = $diskMB
        ColdStartMs = Get-Median $coldMs
        RamMB = Get-Median $ramMB
        RawCold = ($coldMs -join ", ")
        RawRam = ($ramMB -join ", ")
        Note = "Perfil temporal limpio, sin extensiones; cold start hasta primera ventana visible."
    }
}

$results = New-Object System.Collections.Generic.List[object]

Write-Output "=== Measuring Artery ==="
$results.Add((Measure-Artery -ExePath $arteryExe -DistDir $arteryDist -TargetUrl $Url -Count $Runs -Settle $SettleSeconds))

if ($chromeExe) {
    Write-Output "=== Measuring Google Chrome ($chromeExe) ==="
    $results.Add((Measure-ChromiumBrowser -Name "Google Chrome" -ExePath $chromeExe -TargetUrl $Url -Count $Runs -Settle $SettleSeconds))
} else {
    $results.Add([PSCustomObject]@{
        Browser = "Google Chrome"; Version = "N/A"; Status = "No instalado"; DiskMB = 0; ColdStartMs = 0; RamMB = 0; RawCold = "-"; RawRam = "-"; Note = "No se encontró chrome.exe en rutas estándar."
    })
}

if ($edgeExe) {
    Write-Output "=== Measuring Microsoft Edge ($edgeExe) ==="
    $results.Add((Measure-ChromiumBrowser -Name "Microsoft Edge" -ExePath $edgeExe -TargetUrl $Url -Count $Runs -Settle $SettleSeconds))
} else {
    $results.Add([PSCustomObject]@{
        Browser = "Microsoft Edge"; Version = "N/A"; Status = "No instalado"; DiskMB = 0; ColdStartMs = 0; RamMB = 0; RawCold = "-"; RawRam = "-"; Note = "No se encontró msedge.exe en rutas estándar."
    })
}

$osInfo = Get-CimInstance Win32_OperatingSystem
$cpuInfo = Get-CimInstance Win32_Processor | Select-Object -First 1
$ramGB = [math]::Round(($osInfo.TotalVisibleMemorySize / 1MB), 1)
$stamp = Get-Date -Format "yyyy-MM-dd HH:mm"

$lines = New-Object System.Collections.Generic.List[string]
$lines.Add("# Benchmarks de Artery vs. Chrome vs. Edge")
$lines.Add("")
$lines.Add("Mediciones reproducibles ejecutadas en Windows con ``benchmarks/run-benchmarks.ps1``.")
$lines.Add("")
$lines.Add("- **Fecha:** $stamp")
$lines.Add("- **SO:** $($osInfo.Caption) ($($osInfo.Version))")
$lines.Add("- **CPU / RAM:** $($cpuInfo.Name) / $ramGB GB RAM")
$lines.Add("- **URL de prueba:** ``$Url``")
$lines.Add("- **Repeticiones por navegador:** $Runs (se reporta la mediana; espera de estabilización RAM: ${SettleSeconds}s)")
$lines.Add("")
$lines.Add("| Navegador | Versión | Estado | Disco (MB) | Cold Start (ms) | RAM Working Set (MB) | Notas |")
$lines.Add("| :--- | :--- | :--- | ---: | ---: | ---: | :--- |")

foreach ($r in $results) {
    if ($r.Status -eq "Medido") {
        $lines.Add("| $($r.Browser) | $($r.Version) | $($r.Status) | $($r.DiskMB) | $($r.ColdStartMs) | $($r.RamMB) | $($r.Note) |")
    } else {
        $lines.Add("| $($r.Browser) | — | $($r.Status) | — | — | — | $($r.Note) |")
    }
}

$lines.Add("")
$lines.Add("## Muestras brutas")
$lines.Add("")
foreach ($r in $results) {
    if ($r.Status -eq "Medido") {
        $lines.Add("- **$($r.Browser):** Cold Start ms = ``[$($r.RawCold)]`` · RAM MB = ``[$($r.RawRam)]``")
    }
}

$lines.Add("")
$lines.Add("## Metodología")
$lines.Add("")
$lines.Add("- **Disco (MB):** tamaño total de ``dist/`` para Artery y del directorio de instalación del binario para Chrome/Edge. *Nota honesta:* Artery reutiliza **Microsoft Edge WebView2 Runtime** instalado en el sistema operativo, por lo que su huella propia no incluye los binarios compartidos de Chromium.")
$lines.Add("- **Cold Start (ms):**")
$lines.Add("  - En **Artery**, tiempo total de ``artery.exe --smoke-test $Url`` hasta carga completa (``load_finished`` + cierre limpio).")
$lines.Add("  - En **Chrome/Edge**, tiempo hasta aparición de la primera ventana principal (``MainWindowHandle != 0``) con perfil limpio temporal; suele ser menor que ``load_finished`` completo, por lo que la comparación favorece ligeramente a Chrome/Edge.")
$lines.Add("- **RAM Working Set (MB):** suma de ``WorkingSetSize`` de todo el árbol de procesos descendiente tras ${SettleSeconds}s con ``$Url`` abierta.")
$lines.Add("")
$lines.Add("## Cómo reproducir")
$lines.Add("")
$lines.Add('```powershell')
$lines.Add('powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -Runs 3 -Url "https://example.com"')
$lines.Add('```')

Set-Content -Path $OutFile -Value ($lines -join "`n") -Encoding UTF8
Write-Output "=== SAVED $OutFile ==="
$results | Format-Table Browser, Version, Status, DiskMB, ColdStartMs, RamMB -AutoSize
