<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/brand/artery-header-dark.svg">
    <img alt="Artery" src="docs/brand/artery-header-light.svg" width="380">
  </picture>

**A native Windows Chromium browser written in [Blood](https://github.com/anomalyco/blood) with an Arc/Zen GPU interface.**

[Features](#features) · [Benchmarks](#benchmarks) · [Screenshots](#screenshots) · [Quick Start](#quick-start) · [Architecture](#architecture) · [Changelog](artifacts/CHANGELOG.md)

</div>

> [!WARNING]
> **Artery is experimental (`v0.6.0`) and targets Blood `v0.0.23` on Windows x64.**
> Blood itself is early pre-alpha software; expect rapid iteration and breaking changes before `1.0`.

<p align="center">
  <img src="docs/brand/artery-hero.jpg" alt="Artery — Blood-style branching artery emblem" width="900">
</p>

## Why Artery?

Most "lightweight" browsers either wrap HTML/CSS/React around Chromium or drop compatibility with real websites. **Artery** takes a different route:

- **100% web compatibility** via a **dual Chromium engine** — precompiled **CEF Minimal** (`374.25 MB` standalone on disk) or **WebView2** fallback.
- **Native GPU chrome in Blood** (`pkg/ui` + `pkg/svg` + `Allo` typography) — zero DOM, zero JS frameworks, zero Electron overhead in the browser UI.
- **Aggressive, measurable memory & CPU control** — lazy engine boot (`0` child processes on StartPage), 2-stage tab hibernation (`TrySuspend` / `set_audio_muted` → Hard Discard to `0 MB`), and a compiled `O(log N)` tracker blocker (`3,571` domains).

---

## Benchmarks

Impartial 3-way measurements on Windows 11 Pro (Ryzen 5 5500, 31.9 GB RAM, median of 2 runs, 14s observation window, clean profile per run). Full methodology and raw metrics live in [`benchmarks/RESULTS.md`](benchmarks/RESULTS.md).

| Scenario | Artery CEF Minimal (`v0.6.0`) | Artery WebView2 (`v0.6.0`) | Google Chrome (`159`) |
| :--- | ---: | ---: | ---: |
| **Standalone Disk (MB)** | **374.25** (`-29.6%` vs Chrome) | 710.98 | 531.82 |
| **0 tabs (StartPage)** — WS / CPU / Procs | **85.52 MB / 273.45 ms / 1** | 83.68 MB / 281.25 ms / 1 | 582.12 MB / 4,664.10 ms / 11 |
| **1 tab (`example.com`)** — WS / Priv / CPU | **342.76 MB / 176.83 MB / 2,085.95 ms** | 389.30 MB / 228.76 MB / 1,593.75 ms | 602.66 MB / 332.74 MB / 4,921.85 ms |
| **5 tabs** — WS / Priv / CPU / Procs | **501.87 MB / 312.75 MB / 4,585.90 ms / 5** | 544.00 MB / 384.28 MB / 3,718.75 ms / 7 | 1,095.92 MB / 662.77 MB / 9,460.95 ms / 16 |
| **10 tabs** — WS / Priv / CPU / Procs | **443.26 MB / 199.75 MB / 3,515.60 ms / 5** | 444.08 MB / 476.78 MB / 2,906.25 ms / 7 | 1,450.70 MB / 814.54 MB / 11,609.40 ms / 22 |

> On **10 real tabs**, Artery CEF Minimal uses **`-69.4%` WS RAM (`-1,007 MB`)**, **`-75.5%` private RAM (`4.1×` less)**, **`3.3×` less CPU**, **`7.9×` fewer disk read ops**, and **`4.4×` fewer processes** than Google Chrome.

Reproduce locally:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -ArteryMode both -Runs 2 -ObserveSeconds 14
```

---

## Screenshots

<p align="center">
  <img src="docs/media/web-live.png" alt="Artery rendering blood-lang.org inside the framed Arc/Zen viewport" width="900">
</p>

| Editorial Dark (StartPage) | Editorial Light (StartPage) |
| :---: | :---: |
| <img src="docs/media/startpage-dark.png" alt="Editorial Dark StartPage" width="440"> | <img src="docs/media/startpage-light.png" alt="Editorial Light StartPage" width="440"> |

| Hemo Night (StartPage) | Settings & Performance Panel |
| :---: | :---: |
| <img src="docs/media/startpage-hemo.png" alt="Hemo Night StartPage" width="440"> | <img src="docs/media/settings-dark.png" alt="Artery Settings Overlay" width="440"> |

---

## Features

- **Arc/Zen Native GPU Interface:** Squircles, capsules, atmospheric gradients, specular `GlassRim`, GPU shadows, spring motion (`0 ms` instant open on `Ctrl+K` Command Palette), 20 vector Lucide-style icons rasterized at `32×32` (2× HiDPI) via `pkg/svg`, segmented `Personal | Trabajo` workspaces, pinned favorite tiles, and a single-row bottom icon dock.
- **3 Built-In Themes:** `Editorial Dark`, `Editorial Light`, and `Hemo Night`, paired with dual-theme brand assets and **Allo** typography.
- **Dual Chromium Engine:** Switch seamlessly via `--engine cef|webview2|auto` with isolated profile caches (`%LOCALAPPDATA%\Artery\CEF` / `WebView2`). CEF runs with an event-driven `external_message_pump` and deferred tab closing.
- **2-Stage Tab Hibernation & `O(log N)` Blocker:** Background tabs are muted and throttled (Phase 1), then hard-discarded to `0 MB` (Phase 2) and automatically woken on click. Requests are checked against `3,571` compiled tracker domains with an `O(1)` per-tab cached host allowlist fast path.
- **Pure-Blood SQLite WAL Storage:** History, bookmarks, and workspaces persist in `%LOCALAPPDATA%\Artery\artery.db` using `pkg/bsqlite` (WAL mode, `PRAGMA cache_size=-2000`).
- **1-Click Importer & Productivity:** Chrome/Edge bookmark and history import, omnibox bangs/suggestions, compact auto-hide toolbar, and keyboard shortcuts (`Ctrl+L`, `Ctrl+K`, `Ctrl+T`, `Ctrl+W`, `Ctrl+B`, `Ctrl+H`, `Alt+Left/Right/Home`, `F5`).
- **GitHub Releases Auto-Updater:** Isolated `WinHTTP/Schannel` + Windows CNG (`bcrypt.dll`) SHA-256 verifier with atomic apply/rollback script (`scripts/apply-update.ps1`).

---

## Quick Start

**Requirements (Windows x64):** [Blood `v0.0.23`](https://github.com/anomalyco/blood), `clang` (for building the tiny `88.5 KB` CEF subprocess helper), and PowerShell 5.1+.

```powershell
# 1. Load the Blood toolchain environment
. .\scripts\blood-env.ps1

# 2. Fetch SHA-1-verified Spotify CEF Minimal runtime (~173 MB download -> 367 MB staged)
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\fetch-cef.ps1

# 3. Run checks, tests, and build the optimized release binary (~6 MB)
blood check; blood test
blood build artery.app.main --release --opt z --lto thin -o dist/artery.exe

# 4. Launch Artery with CEF Minimal (or --engine webview2)
.\dist\artery.exe --engine cef --fresh
```

Useful flags:

```powershell
.\dist\artery.exe --engine cef --fresh --theme light
.\dist\artery.exe --engine cef --fresh --theme hemo
.\dist\artery.exe --engine cef --url "https://blood-lang.org"
.\dist\artery.exe --engine webview2 --fresh
.\dist\artery.exe --engine cef --fresh --multi-tab "https://example.com,https://blood-lang.org,https://github.com"
```

---

## Architecture

Artery follows a **Modular Monolith + Vertical Slice Architecture + Hexagonal Ports** layout with strict `< 300 LoC` per source file and capability/FFI isolation:

| Layer | Path | Purpose |
| :--- | :--- | :--- |
| **Ports** | `packages/core/` | Hexagonal `service` contracts (`WebEngine`, `ReleaseGateway`, stores, importer) — `caps: []` |
| **Slices (10)** | `packages/features/*` | `chrome_ui`, `navigation`, `omnibox`, `tabs`, `command_palette`, `history`, `bookmarks`, `importer`, `releases`, `memory_guard` — `caps: []` |
| **Adapters** | `packages/adapters/*` | `cef_win` (C23 dynamic `libcef.dll` + owned `WS_POPUP` host), `webview2_win` (COM + `WS_POPUP` host), `store_sqlite` (`pkg/bsqlite` WAL), `browser_import_win`, `github_updates_win` (`WinHTTP/Schannel` + CNG SHA-256) |
| **Composition Root** | `packages/app/` | CLI parsing, dual-engine `provide` wiring, `pkg/svg` icon rasterization, GPU window loop |

Further documentation (Living Docs):
- [Project Overview](artifacts/project_overview.md)
- [Architecture & ADRs](artifacts/architecture/architecture.md)
- [Design System (Arc/Zen GPU)](artifacts/architecture/design_system.md)
- [Changelog](artifacts/CHANGELOG.md)

---

## Credits & License

- Built by **Victor Engineer**.
- Licensed under the [MIT License](LICENSE). See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for Blood, CEF/Chromium, WebView2, Allo (`SIL OFL 1.1`), iconography, and brand-asset notices.
- Powered by [Blood](https://github.com/anomalyco/blood) (`anomalyco/blood`).
