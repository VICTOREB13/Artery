# Artery v0.7.0 — Launch Social Pack

Ready-to-paste copy for announcing **Artery v0.7.0** (attach `artery-v070-launch.mp4` from the [v0.7.0 GitHub Release](https://github.com/VICTOREB13/Artery/releases/tag/v0.7.0) and `docs/media/web-live.png`).

Links:
- Repo: `https://github.com/VICTOREB13/Artery`
- Latest Windows x64 Installer: `https://github.com/VICTOREB13/Artery/releases/latest`

---

## X (Twitter) Thread — English

**Tweet 1 (attach `artery-v070-launch.mp4`):**
> I built a native Windows Chromium browser in Blood (`anomalyco/blood`).
>
> Meet **Artery v0.7.0** — real Chromium (CEF Minimal / WebView2) paired with a 100% native Blood GPU interface (`pkg/ui` + Allo), zero Electron, zero React, zero DOM chrome.
>
> 10 real tabs vs Chrome 159:
> • 3.3× less private RAM (239.7 MB vs 787.6 MB)
> • 3.1× less CPU
> • 7.8× fewer disk read ops
> • 29.6% smaller on disk (374.6 MB vs 531.8 MB)
>
> Open source (MIT) + double-click installer 👇

**Tweet 2:**
> Why not just build another thin WebView wrapper?
>
> Every piece of browser chrome in Artery is native GPU code in Blood:
> • Blood Press × Arc Pulse UX (`#090909` / `#ff2542`, `1px` hairlines, spring-driven pills & collapsible sidebar)
> • Pure `packages/components` (`caps: []`)
> • `Ctrl+K` Command Palette (`0 ms` `.Snap`)
> • 2-stage hibernation (mute/throttle → hard discard to `0 MB`)
> • Compiled `O(log N)` tracker blocker (`3,571` domains)
> • Pure-Blood SQLite WAL history & bookmarks

**Tweet 3:**
> Honest caveats: Artery is experimental (`v0.7.0`) and Blood is early pre-alpha (`v0.0.23`), targeting Windows x64.
>
> Benchmarks are 100% reproducible (`benchmarks/run-benchmarks.ps1`, clean profiles, median of 2 runs, 14s window).
>
> Download `Artery-Setup-v0.7.0-win-x64.exe` or read the code:
> https://github.com/VICTOREB13/Artery
> https://github.com/VICTOREB13/Artery/releases/latest

---

## Hilo de X (Twitter) — Español

**Tweet 1 (adjuntar `artery-v070-launch.mp4`):**
> Construí un navegador Chromium nativo para Windows escrito en Blood (`anomalyco/blood`).
>
> Les presento **Artery v0.7.0**: motor Chromium real (CEF Minimal / WebView2) con interfaz 100% nativa GPU en Blood (`pkg/ui` + Allo). Sin Electron, sin React y sin DOM en la interfaz.
>
> 10 pestañas reales vs Chrome 159:
> • 3,3× menos RAM privada (239,7 MB vs 787,6 MB)
> • 3,1× menos CPU
> • 7,8× menos operaciones de lectura en disco
> • 29,6% más ligero en disco (374,6 MB vs 531,8 MB)
>
> Código abierto (MIT) + instalador de doble clic 👇

**Tweet 2:**
> Lo que vive en Blood nativo dentro de Artery:
> • UI **Blood Press × Arc Pulse** (`#090909` / `#ff2542`, animaciones con resorte, píldoras deslizantes, barra lateral colapsable)
> • Paleta `Ctrl+K` en `0 ms`
> • Hibernación en 2 fases (hasta descarte duro a `0 MB`)
> • Bloqueador `O(log N)` de `3.571` rastreadores
> • SQLite WAL puro para historial y marcadores
> • Instalador Windows por usuario (sin UAC)

**Tweet 3:**
> Nota honesta: es experimental (`v0.7.0`) sobre Blood `v0.0.23` en Windows x64.
>
> Todos los benchmarks son reproducibles con `benchmarks/run-benchmarks.ps1` en perfiles limpios.
>
> Repo: https://github.com/VICTOREB13/Artery
> Instalador: https://github.com/VICTOREB13/Artery/releases/latest

---

## LinkedIn Post — Español

Hoy libero públicamente **Artery v0.7.0**, un navegador de escritorio experimental para Windows x64 escrito en **Blood** (`anomalyco/blood`) con motor Chromium real (**CEF Minimal** + **WebView2** de respaldo).

En lugar de envolver HTML/CSS/React sobre Chromium, Artery separa el motor web (compatibilidad 100% con sitios reales) de una interfaz GPU nativa renderizada con `pkg/ui` y tipografía **Allo**, bajo una arquitectura de Monolito Modular, Vertical Slices y puertos hexagonales (cero archivos propios > 300 LoC).

**Resultados reproducibles vs Google Chrome 159 (10 pestañas reales, perfil limpio, mediana de 2 corridas, 14s):**
- **RAM privada:** `239.72 MB` vs `787.63 MB` (`-69.6%`, `3.3×` menos)
- **Working Set RAM:** `496.58 MB` vs `1,431.37 MB` (`-65.3%`, `-934.79 MB`)
- **CPU:** `4,210.90 ms` vs `13,085.95 ms` (`3.1×` menos)
- **Lecturas / Escrituras en disco:** `7.8×` / `5.2×` menos operaciones
- **Procesos:** `7` vs `21.5` (`3.1×` menos)
- **Tamaño autocontenido en disco:** `374.62 MB` vs `531.82 MB` (`-29.6%`)

Incluye UI **Blood Press × Arc Pulse**, hibernación de pestañas en 2 fases hasta `0 MB`, bloqueador `O(log N)` de `3,571` rastreadores, SQLite WAL puro, paleta `Ctrl+K` instantánea (`0 ms`), importador 1-clic de Chrome/Edge e instalador doble clic para Windows x64.

Repositorio (MIT): https://github.com/VICTOREB13/Artery
Descarga directa: https://github.com/VICTOREB13/Artery/releases/latest

#BloodLang #Chromium #SystemsProgramming #OpenSource #Windows

---

## Show HN

**Title:**
> Show HN: Artery – A native Windows Chromium browser written in Blood (3.3× less private RAM)

**Text:**
> Hi HN! I've been testing the new Blood programming language (`anomalyco/blood`, v0.0.23) by building a real Windows x64 desktop browser: **Artery** (v0.7.0, MIT).
>
> Repo: https://github.com/VICTOREB13/Artery
> Installer: https://github.com/VICTOREB13/Artery/releases/latest
>
> Architecture:
> - Hexagonal Modular Monolith + Vertical Slices (`caps: []` on core, components, and all 10 feature slices; FFI isolated in adapters).
> - Dual Chromium engine behind `service WebEngine`: self-contained CEF Minimal `158.0.7` (event-driven Win32 pump, Alloy runtime, `WS_POPUP` host over Blood's `WS_EX_NOREDIRECTIONBITMAP` DXGI window) with automatic fallback to WebView2.
> - Browser chrome rendered 100% natively on GPU via Blood's `pkg/ui` + `pkg/svg` + Allo font (no Electron, no React, no DOM chrome).
> - Pure-Blood SQLite WAL (`pkg/bsqlite`), 2-stage tab hibernation (mute/throttle → hard discard to `0 MB`), compiled `O(log N)` 3,571-domain tracker blocker with `O(1)` per-tab host allowlist cache, WinHTTP/Schannel + CNG SHA-256 updater.
>
> Reproducible 3-way benchmarks vs Google Chrome 159.0.8154.113 (Windows 11, Ryzen 5 5500, clean profiles, median of 2 runs, 14s observation window — `benchmarks/RESULTS.md`):
> - Standalone disk: **374.62 MB** vs Chrome **531.82 MB** (`-29.6%`)
> - 0 tabs (StartPage): **83.70 MB** WS / **79.89 MB** priv / **1** proc vs Chrome **580.76 MB** WS / **277.36 MB** priv / **11** procs
> - 10 tabs: **496.58 MB** WS (`-65.3%`), **239.72 MB** priv (`-69.6%`, `3.3×` less), **4,210.90 ms** CPU (`3.1×` less), **7.8×** fewer read ops, **7** procs vs **21.5**
>
> Caveats: Blood is early pre-alpha, this is Windows-only for now, and there's no extensions/passwords/sync yet. Happy to answer questions about Blood's `pkg/ui`, capability isolation, CEF's `external_message_pump`, or the benchmark methodology!

---

## Reddit (`r/programming` / `r/browsers` / `r/BloodLang`)

**Title:**
> I built Artery v0.7.0 — an open-source Windows Chromium browser written in Blood with a native GPU UI (3.3× less private RAM & 3.1× less CPU than Chrome on 10 tabs)

**Body:**
> I wanted to stress-test **Blood** (`anomalyco/blood`, v0.0.23) on a real desktop application, so I built **Artery** — a Windows x64 browser that keeps 100% web compatibility (dual Chromium engine: self-contained CEF Minimal `158.0.7` or WebView2) while replacing the entire browser chrome, storage, hibernation governor, palette, and updater with native Blood code.
>
> **Links:**
> - GitHub (MIT): https://github.com/VICTOREB13/Artery
> - Double-click Windows installer: https://github.com/VICTOREB13/Artery/releases/latest
> - Benchmarks script & raw results: `benchmarks/run-benchmarks.ps1` / `benchmarks/RESULTS.md`
>
> **What's inside v0.7.0:**
> - Native GPU **Blood Press × Arc Pulse** UI (`packages/components`, zero Electron/DOM/JS) with 3 themes, SVG favicons, spring-driven transitions, collapsible sidebar, magnifying dock, and `0 ms` `Ctrl+K` Command Palette.
> - Event-driven Win32 CEF scroll pump + instant close-tab restore.
> - 2-stage tab hibernation (mute/throttle → hard discard to `0 MB`) + `O(log N)` 3,571-domain tracker blocker.
> - Pure-Blood SQLite WAL history/bookmarks & 1-click Chrome/Edge importer.
>
> **10-tab benchmark vs Chrome 159 (clean profiles, median of 2 runs, 14s):**
> - Disk: **374.62 MB** vs **531.82 MB** (`-29.6%`)
> - Working Set RAM: **496.58 MB** vs **1,431.37 MB** (`-65.3%`)
> - Private RAM: **239.72 MB** vs **787.63 MB** (`-69.6%`)
> - CPU: **4,210.90 ms** vs **13,085.95 ms** (`3.1×` less)
> - Processes: **7** vs **21.5**
>
> Note: experimental software built on pre-alpha Blood (`v0.0.23`), Windows x64 only. Feedback and PRs welcome!
