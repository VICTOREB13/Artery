<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/brand/artery-header-dark.svg">
    <img alt="Artery" src="docs/brand/artery-header-light.svg" width="380">
  </picture>

**A native Windows Chromium browser written in [Blood](https://github.com/anomalyco/blood) with a Blood Press × Arc Pulse GPU interface.**

[Download](#download-windows-x64) · [Benchmarks](#benchmarks) · [Screenshots](#screenshots) · [Features](#features) · [Build from Source](#build-from-source) · [Architecture](#architecture) · [Changelog](artifacts/CHANGELOG.md)

</div>

> [!WARNING]
> **Artery is experimental (`v0.8.2`) and targets Blood `v0.0.30` on Windows x64.**
> Blood itself is early pre-alpha software; expect rapid iteration and breaking changes before `1.0`.

<p align="center">
  <img src="docs/brand/artery-hero.jpg" alt="Artery — Blood-style branching artery emblem" width="900">
</p>

## Watch Artery v0.7.0 in Action

<p align="center">
  <a href="docs/media/artery-v070-launch.mp4">
    <img src="docs/media/artery-v070-launch.webp" alt="Artery v0.7.0 launch promo video (rendered in Blood with bloodyframes)" width="900">
  </a>
</p>
<p align="center">
  <sub>Rendered directly in Blood with <code>bloodyframes</code> · <a href="docs/media/artery-v070-launch.mp4">Download full 1080p MP4 (1.52 MB)</a></sub>
</p>

## Download (Windows x64)

Grab the latest double-click installer from GitHub Releases (per-user install under `%LOCALAPPDATA%\Programs\Artery` — no admin UAC prompt required):

- **Installer (recommended):** [`Artery-Setup-v0.7.0-win-x64.exe`](https://github.com/VICTOREB13/Artery/releases/latest)
- **Portable archive:** `artery-v0.7.0-win-x64.zip` (extract anywhere and run `artery.exe`)
- **Integrity:** verify downloads against `SHA256SUMS.txt` attached to every release.

Both packages ship the self-contained **CEF Minimal `158.0.7`** Chromium runtime and fall back cleanly to system **WebView2** via `--engine webview2`.

## Why Artery?

Most "lightweight" browsers either wrap HTML/CSS/React around Chromium or drop compatibility with real websites. **Artery** takes a different route:

- **100% web compatibility** via a **dual Chromium engine** — precompiled **CEF Minimal** (`374.62 MB` standalone on disk) or **WebView2** fallback.
- **Native GPU chrome in Blood** (`pkg/ui` + `pkg/svg` + `Allo` typography) — zero DOM, zero JS frameworks, zero Electron overhead in the browser UI.
- **Aggressive, measurable memory & CPU control** — lazy engine boot (`1` process on StartPage), 2-stage tab hibernation (`TrySuspend` / `set_audio_muted` → Hard Discard to `0 MB`), and a compiled `O(log N)` tracker blocker (`3,571` domains).

---

## Benchmarks

Impartial 3-way measurements on Windows 11 Pro (Ryzen 5 5500, 31.9 GB RAM, median of 2 runs, 14s observation window, clean profile per run). Full methodology and raw metrics live in [`benchmarks/RESULTS.md`](benchmarks/RESULTS.md).

| Scenario | Artery CEF Minimal (`v0.7.0`) | Artery WebView2 (`v0.7.0`) | Google Chrome (`159`) |
| :--- | ---: | ---: | ---: |
| **Standalone Disk (MB)** | **374.62** (`-29.6%` vs Chrome) | 711.35 | 531.82 |
| **0 tabs (StartPage)** — WS / Priv / Procs | **83.70 MB / 79.89 MB / 1** | 83.82 MB / 80.10 MB / 1 | 580.76 MB / 277.36 MB / 11 |
| **1 tab (`example.com`)** — WS / Priv / CPU | **326.29 MB / 174.13 MB / 2,515.65 ms** | 387.18 MB / 213.88 MB / 2,070.35 ms | 589.24 MB / 281.92 MB / 4,953.10 ms |
| **5 tabs** — WS / Priv / CPU / Procs | **660.08 MB / 399.28 MB / 7,570.30 ms / 7** | 662.08 MB / 426.42 MB / 4,539.05 ms / 9.5 | 1,083.35 MB / 625.91 MB / 10,515.65 ms / 16.5 |
| **10 tabs** — WS / Priv / CPU / Procs | **496.58 MB / 239.72 MB / 4,210.90 ms / 7** | 532.92 MB / 329.24 MB / 3,718.75 ms / 9.5 | 1,431.37 MB / 787.63 MB / 13,085.95 ms / 21.5 |

> On **10 real tabs**, Artery CEF Minimal uses **`-65.3%` WS RAM (`-934.79 MB`)**, **`-69.6%` private RAM (`3.3×` less)**, **`3.1×` less CPU**, **`7.8×` fewer disk read ops**, **`5.2×` fewer disk write ops**, and **`3.1×` fewer processes** than Google Chrome — while shipping **`-29.6%` smaller** on disk.

Reproduce locally:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -ArteryMode both -Runs 2 -ObserveSeconds 14
```

---

## Screenshots

<p align="center">
  <img src="docs/media/web-live.png" alt="Artery v0.7.0 rendering blood-lang.org inside the Blood Press shell" width="900">
</p>

| Editorial Dark (StartPage) | Editorial Light (StartPage) |
| :---: | :---: |
| <img src="docs/media/startpage-dark.png" alt="Editorial Dark StartPage" width="440"> | <img src="docs/media/startpage-light.png" alt="Editorial Light StartPage" width="440"> |

| Hemo Night (StartPage) | Settings & Performance Panel |
| :---: | :---: |
| <img src="docs/media/startpage-hemo.png" alt="Hemo Night StartPage" width="440"> | <img src="docs/media/settings-dark.png" alt="Artery Settings Overlay" width="440"> |

<p align="center">
  <img src="docs/media/changelog-dark.png" alt="Artery v0.7.0 filterable Novedades changelog overlay" width="760">
</p>

---

## Features

- **Blood Press × Arc Pulse Native GPU UI (`packages/components/`):** Obsidian `#090909` canvas, warm `#e3e1dd` ink, crimson `#ff2542` stamps, `1px` hairlines, sharp `2px` corners, zero muddy halos, gliding `v.shared` pills (`Personal | Trabajo`, `Eco | Balanceado`, `Novedades` filters, `[ACTIVO]` stamp, active tab bar), spring-sliding collapsible sidebar with 2 large featured pinned tiles (`Google` & `GitHub`), magnifying bottom icon dock, living `pulse_dot` & continuous `loading_beam` (`ui.canvas.Drift`), star 6-spark burst, hover-tilting ink stamp, floating non-blocking toasts, and `0 ms` instant `Ctrl+K` Command Palette.
- **Native Windows Identity & Real SVG Favicons:** Supersampled 7-size PE-embedded `artery.ico` (`16..256px`), DWM dark frame styling from frame 1, 20 vector Lucide-style icons (`32×32` 2× HiDPI), and SVG favicons including a dark-ink GitHub variant for `Editorial Light`.
- **3 Built-In Themes:** `Editorial Dark`, `Editorial Light`, and `Hemo Night`, paired with **Allo** typography.
- **Dual Chromium Engine with Smooth Scroll:** Switch seamlessly via `--engine cef|webview2|auto` with isolated caches. CEF runs an event-driven Win32 pump (`WM_ARTERY_CEF_PUMP`, `--enable-smooth-scrolling`, `--enable-gpu-rasterization`) with instant tab-close restore.
- **2-Stage Tab Hibernation & `O(log N)` Blocker:** Background tabs are muted and throttled (Phase 1), then hard-discarded to `0 MB` (Phase 2) and automatically woken on click. Requests are checked against `3,571` compiled tracker domains with an `O(1)` per-tab cached host allowlist fast path.
- **Pure-Blood SQLite WAL Storage:** History, bookmarks, and workspaces persist in `%LOCALAPPDATA%\Artery\artery.db` using `pkg/bsqlite` (WAL mode, `PRAGMA cache_size=-2000`).
- **1-Click Importer, Filterable Changelog & Productivity:** Chrome/Edge bookmark and history import, omnibox bangs/suggestions, compact auto-hide toolbar, category-filtered `Novedades` (`Todas | Velocidad | Diseño | Estabilidad`), and keyboard shortcuts (`Ctrl+L`, `Ctrl+K`, `Ctrl+T`, `Ctrl+W`, `Ctrl+B`, `Ctrl+H`, `Alt+Left/Right/Home`, `F5`).
- **GitHub Releases Auto-Updater:** Isolated `WinHTTP/Schannel` + Windows CNG (`bcrypt.dll`) SHA-256 verifier with atomic apply/rollback script (`scripts/apply-update.ps1`).

---

## Build from Source

**Requirements (Windows x64):** [Blood `v0.0.30`](https://github.com/anomalyco/blood), `clang` (for building the tiny `88.5 KB` CEF subprocess helper), Python 3 (for embedding `artery.ico`), and PowerShell 5.1+.

```powershell
# 1. Load the Blood toolchain environment
. .\scripts\blood-env.ps1

# 2. Fetch SHA-1-verified Spotify CEF Minimal runtime (~173 MB download -> 367 MB staged)
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\fetch-cef.ps1

# 3. Run checks, lint, tests, build release binary, and embed PE icon
blood check; blood lint; blood test
blood build artery.app.main --release --opt z --lto thin -o dist/artery.exe
python scripts/embed-ico.py dist/artery.exe assets/brand/artery.ico

# 4. Launch Artery with CEF Minimal (or --engine webview2)
.\dist\artery.exe --engine cef --fresh
```

Useful flags:

```powershell
.\dist\artery.exe --engine cef --fresh --theme light
.\dist\artery.exe --engine cef --fresh --theme hemo
.\dist\artery.exe --engine cef --url "https://blood-lang.org"
.\dist\artery.exe --engine webview2 --fresh
.\dist\artery.exe --engine cef --fresh --open-settings
.\dist\artery.exe --engine cef --fresh --open-changelog
.\dist\artery.exe --engine cef --fresh --multi-tab "https://example.com,https://blood-lang.org,https://github.com"
```

### Native Headless UI Audit (`artery-audit.exe`)

Artery ships a 100%-Blood 4-layer frontend audit tool (`packages/tools/ui_audit/` + `packages/adapters/win_audit_win/`) with zero Python runtime dependency and zero desktop popups (runs off-screen via `CREATE_NO_WINDOW` and CEF 158 windowless OSR):

```powershell
# Build the native audit CLI
blood build artery.ui_audit.main --release --opt z --lto thin -o dist/artery-audit.exe

# Layer 1 & 2: deterministic caliper (layout, WCAG 2.2 AA contrast, hover invariance, <800 nodes)
blood test -k caliper --show-output
.\dist\artery-audit.exe caliper --format text

# Layer 3: full headless capture matrix, 4x NN macro-crops, motion filmstrips, and OSR scroll bench
.\dist\artery-audit.exe run-all --exe dist/artery.exe --out _workspace/audit
```

---

## Architecture

Artery follows a **Modular Monolith + Vertical Slice Architecture + Hexagonal Ports** layout with strict `< 300 LoC` per source file and capability/FFI isolation:

| Layer | Path | Purpose |
| :--- | :--- | :--- |
| **Ports** | `packages/core/` | Hexagonal `service` contracts (`WebEngine`, `ReleaseGateway`, stores, importer) — `caps: []` |
| **Design Kit** | `packages/components/` | Extract-Ready 3-layer generic kit (`<Msg>`, `caps: []`): Layer 1 headless behaviors (`MotionPolicy`, `ClosingState`, `RovingFocus`, `SelectionState`, `HoldConfirm`), `DesignTheme`, `RadiusScale`, WCAG 2.2 AA contrast math, frequency-gated motion, `fx.blood` |
| **Slices (10)** | `packages/features/*` | `ui`, `navigation`, `omnibox`, `tabs`, `command_palette`, `history`, `bookmarks`, `importer`, `releases`, `memory_guard` — `caps: []` |
| **Adapters** | `packages/adapters/*` | `cef_win` (C23 dynamic `libcef.dll` + owned `WS_POPUP` host + Win32 scroll pump), `webview2_win` (COM + `WS_POPUP` host), `store_sqlite` (`pkg/bsqlite` WAL), `browser_import_win`, `github_updates_win` (`WinHTTP/Schannel` + CNG SHA-256) |
| **Composition Root** | `packages/app/` | CLI parsing, dual-engine `provide` wiring, `pkg/svg` icon/favicon rasterization, GPU window loop |

Further documentation (Living Docs):
- [Project Overview](artifacts/project_overview.md)
- [Architecture & ADRs](artifacts/architecture/architecture.md)
- [Design System (Blood Press × Arc Pulse)](artifacts/architecture/design_system.md)
- [Changelog](artifacts/CHANGELOG.md)
- [HTML Design Lab](docs/design-lab/README.md)

---

## Credits & License

- Built by **Victor Engineer**.
- Licensed under the [MIT License](LICENSE). See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for Blood, CEF/Chromium, WebView2, Allo (`SIL OFL 1.1`), iconography, and brand-asset notices.
- Powered by [Blood](https://github.com/anomalyco/blood) (`anomalyco/blood`).
