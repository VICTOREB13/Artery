---
title: Changelog
tipo: changelog
estado: activo
fecha: 2026-12-25
tags: [changelog, artery, blood, releases, trazabilidad]
---

# Changelog

Registro histórico cronológico de hitos y releases de **Artery** (mantenido por el Orquestador o `W3 Release Scribe` al cerrar versiones; consulta también [Visión General](./project_overview.md)).

## [Unreleased]

- Base limpia tras `v0.8.2` para continuar con **v0.9.0**.

## [0.8.2] - 2027-01-01

### Added
- **Auditoría frontend nativa en 4 capas (100% Blood, cero Python) (Issues #67, #68, #69):**
  - **Capa 1 (`pkg/ui/inspect`):** `packages/components/caliper_tests.blood` y `packages/features/ui/chrome_caliper_tests.blood` validando layout, contraste WCAG 2.2 AA (`≥ 4.5:1` / `≥ 3.0:1`), invariancia en *hover*/activo/toast y presupuesto `< 800` nodos.
  - **Capa 2 & 3 (`packages/tools/ui_audit/` + `packages/adapters/win_audit_win/`):** CLI unificado `dist/artery-audit.exe` (`caliper`, `capture-matrix`, `filmstrip`, `bench-scroll`, `run-all`) con codificador PNG/zlib/CRC32 y fuente bitmap `5×7` en Blood puro (`png_canvas.blood`), 7 capturas HiDPI, 7 macro-recortes `4× NN`, 3 filmstrips (`f0` pre-disparo) y checks fail-closed (`blank_frame`, `blank_viewport`, `toast_not_visible`, `no_motion_detected`, `node_budget`, `missing_hover_target`).
  - **Ejecución 100% headless sin ventanas ni terminales:** flags `--headless`/`--offscreen` (auto-activos en `--smoke-test`), `CREATE_NO_WINDOW` + `SW_SHOWNOACTIVATE`, `FloatingPanel` oculto al nacer + `artery_wv2_park_offscreen` (`-8000, -8000`, sin `WS_EX_TOPMOST`), y **CEF 158 windowless OSR** (`artery_cef_osr.c`, `Local\ArteryCefOsr_<pid>` seqlock con validación de dimensiones previa a multiplicar y rechazo `ERROR_ALREADY_EXISTS`).

### Changed
- **Actualización a Blood `v0.0.30`:** migrado el workspace (`package.lock`, `.github/workflows/{harness-ci,release}.yml`, `scripts/blood-env.ps1`, `THIRD_PARTY_NOTICES.md`) a `motion.{Spring,Token}`, `ui.Size`, `.Random` en `bsqlite`, dependencias explícitas (`artery.components`, `ui.tokens`) y `w.slab.v.decl.len()`.

### Fixed
- **Rotación real de recarga en Windows DX12:** `reload_spinner_icon` (`packages/components/fx.blood`) renderiza el icono `↻` en GPU canvas evitando que `Style.rotation` sea no-op cuando `rotation_supported == false` en DX12 (sin doble rotación en `chrome_topbar_v3.blood`).
- **Alineación, contraste y versión:** `APP_VERSION = "0.8.2"`, tarjetas de tema de altura uniforme con bordes en muestras claras, botones de `Ajustes` centrados, badge `ESTABILIDAD` opaco AA, pestaña activa `'01'` y metadatos de paleta con contraste AA, estrella activa sobre `surface_raised`, y `pulse_dot` con `low: 0.88` en tema claro.
- **Guardia de overflow OSR y OSR `get_window_handle`:** validación `ow <= 1920 && oh <= 1200` antes de multiplicar en `artery_audit_win.c` y `artery_cef_osr.c` (hallazgo bloqueante de `W3-risk-reviewer`), y guarda `artery_cef_osr_enabled()` en `artery_cef_tabs.c` para no redimensionar `BloodUiWindowClass` en modo windowless.

### Verified
- `blood check --all-errors`, `blood lint` (`exit 0`), `blood test` (`185/185`), smoke headless CEF y WebView2 (`exit 0`), `artery-audit.exe run-all` (`status=PASS`, `13` escenarios, `0` hallazgos, `max_nodes=245`, `3/3` filmstrips `PASS`, `scroll_bench` `PASS`), `W2-blind-critic` **`PASS`** (0 bloqueantes) y `W3-risk-reviewer` listo tras corregir el overflow `osr_bytes`.

## [0.8.1] - 2026-12-26

### Fixed
- **Toast flotante real sin dividir la pantalla (50/50):** `chrome` pasa a `v.stack` con `shell_row` (`sidebar` + `main`) y `toast_layer` como hermano superpuesto en la esquina inferior derecha; retirada la marca `v.decorative()` del contenedor del toast para exponer su texto en el árbol de accesibilidad (`fx.blood`, `chrome_shell_view.blood`).
- **Estrella de marcadores e iconos reactivos `48×48`:** deshabilitada la estrella en StartPage (sin URL vacía ni falso `"Marcador guardado."`), rasterización SVG subida a `48×48` con `star-fill` en carmesí real y `shield` HTTPS en esmeralda, escala en reposo fijada en `1.0×` incluso guardada, destello `star_burst_fx` monotónico `0 -> 1` dibujado **encima** del botón solo al guardar, iconos de barra unificados a `15.0pt` y micro-animaciones reactivas (`←` `-3.5pt`, `→` `+3.5pt`, `↻` giro `360°`, `⌂` asentamiento) con `SPRING_PRESS`.
- **Scroll y carga fluida en `blood-lang.org` (CEF):** reemplazado `SetTimer(..., 1ms)` en reentrada por ráfagas acotadas QPC (`≤ 6.0 ms`, `≤ 8` iteraciones) + `PostMessageW` y `g_pump_tid` anti-carrera; `timeBeginPeriod(1)` dinámico desde `winmm.dll` solo mientras la ventana es visible; heartbeat `33 ms` y clamp `[0, 33] ms`; caché de disco `256 MB`, `--enable-accelerated-2d-canvas`, retiro de `IntensiveWakeUpThrottling` y `RDW_UPDATENOW`; validación de `artery_cef_host_init()` y corrección del rechazo de pestañas sin sobreescribir slots activos (`artery_cef_tabs.c`).
- **Integración de auditorías DeepSeek (`components`, `ui`, `cef`):** `MotionPolicy.fade_spring` (preserva *fades* bajo movimiento reducido), `overlay_card`/omnibox/StartPage sin `clip_children` para no recortar anillos de foco, badges opacos AA, retiro de `pressed_opacity` en controles con texto, estados `ui.SELECTABLE | ui.SELECTED`, `Ctrl+K` unificado a `.Palette(.Toggle)`, `policy` propagado a overlays y `draw_brand_footer`, errores de marcadores en español, eliminación de `ui.tokens` sin usar y helpers muertos, y correcciones en `HoldConfirm`/`ClosingState`/`RovingFocus`.

### Changed
- **Renombre de paquete:** `packages/features/chrome_ui` → `packages/features/ui` (`artery.ui`), incluyendo `workspace.blood`, `packages/app/`, `.github/workflows/harness-ci.yml`, `README.md` y `architecture.md`.

### Verified
- Tests añadidos para `toast_layer` sin división de ancho, `fade_spring`, `HoldConfirm(0)`, `ClosingState` retarget, `RovingFocus.prev` fuera de rango y visibilidad semántica de `toast_txt`.

## [0.8.0] - 2026-12-26

### Changed
- **Repositorio limpio y `Blood CI` nativo:** `.agents/`, `AGENTS.md` y el scaffolding Bun heredado (`src/`, `package.json`, `bun.lock`, `bunfig.toml`) quedan fuera del repositorio público; `.github/workflows/harness-ci.yml` valida `blood pkg fetch`, `check`, `lint`, `test`, gate `< 300 LoC` y gate de frontera *Extract-Ready* en `packages/components/`.
- **Sistema de componentes *Extract-Ready* en 3 capas (`packages/components/`):**
  - Capa 1 (`headless.blood`): `MotionPolicy` (`reduced_motion`, `tempo`), `ClosingState`, `RovingFocus` (LTR/RTL), `SelectionState` y `HoldConfirm` (`900ms`).
  - Capa 2 (`tokens.blood`, `contrast.blood`, `motion.blood`, `fx.blood`, `media.blood`, `badge`, `button`, `controls`, `surface`): `DesignTheme` genérico sin símbolos de navegador, `RadiusScale.from_base(R)`, bordes oscuros translúcidos, `focus_ring`, tokens de movimiento por frecuencia y `scale_press` (`0.97` / `0.985`).
  - Capa 3 (`chrome_ui`): constantes de geometría del navegador y favicons devueltos a `chrome_theme.blood` / `chrome_icons.blood`; eliminada la escala en *hover* en tarjetas rápidas, fijadas, sello, dock y tarjetas de tema activas (`Regla B4`).
- **Accesibilidad y óptica:** lectura nativa de `SPI_GETCLIENTAREAANIMATION` en Windows (`artery_wv2_prefers_reduced_motion` + flag CLI `--reduced-motion`) y compensación óptica `stroke-width="2.25"` al rasterizar iconos `14–16px` (`app_icons.blood`).

### Verified
- Tests WCAG 2.2 AA (`≥ 4.5:1` texto/acento, `≥ 3.0:1` borde fuerte/foco) en los 3 temas, tests de Capa 1 *headless*, `RadiusScale` y `optical_stroke_width`.

## [0.7.0] - 2026-12-25

### Added
- **Paquete puro `packages/components` (`artery.components`, `caps: []`) (Issue #62):**
  - Kit reutilizable genérico (`<Msg>`) sin dependencias de dominio: `tokens.blood` (paletas **Blood Press** `Editorial Dark`, `Editorial Light`, `Hemo Night`), `motion.blood` (`SPRING_SNAP`, `SPRING_PILL`, `SPRING_SIDEBAR`, `SPRING_BOUNCE_S`, `TOKEN_BOUNCE`, `TOKEN_SPIN`, `TOKEN_PANEL`, `zoom_scale`, `spin_angle`), `fx.blood` (`pulse_dot`, `loading_beam`, `star_burst_fx`, `toast_banner`), `media.blood` (`IconSet`, `FaviconSet`), `badge.blood`, `button.blood`, `controls.blood` (`sliding_segment_item`, `toggle_row` sobre `ui.kit.switch_sized`) y `surface.blood`.
- **Rediseño nativo Blood Press × Arc Pulse UX en Blood GPU (Issue #62):**
  - Estética obsidiana `#090909` con tinta cálida `#e3e1dd`, sellos carmesí `#ff2542`, líneas de `1px`, esquinas `2px` y cero halos difusos en `Ajustes` y controles (`VIEWPORT_INSET = 0.0`).
  - Toggle de barra lateral junto al isotipo `ARTERY` dentro del sidebar (y solo aparece en la barra superior cuando está recogida), **2 fijadas grandes** (`Google` y `GitHub` `26×26`), StartPage `"Web nativa. Cero lastre."` con botón `IR` centrado, sello inclinable `CHROMIUM · BLOOD` y favicons SVG reales (incluyendo variante oscura de GitHub en `Editorial Light`).
  - Paridad completa de micro-interacciones: `v.shared` para píldoras deslizantes (`Personal | Trabajo`, `Eco | Balanceado`, filtros de `Novedades`, `[ACTIVO]` y barra de pestaña activa), sidebar deslizante con resorte, dock inferior amplificador (`1.24×`/`1.10×`), índices `01`/`02` + `×` al hover y truncado UTF-8 seguro a 1 línea, `pulse_dot` (`Drift.Breathe`), `loading_beam` (`Drift.Slide`), `star_burst_fx` de 6 chispas, toast flotante (`overlay: true, blocks_input: false`) y `Ctrl+K` instantáneo (`0 ms`).
  - Cronología `Novedades` editorial con filtros por categoría (`Todas | Velocidad | Diseño | Estabilidad`).
- **Instalador Windows doble clic e identidad nativa (Issue #61):**
  - `assets/brand/artery.ico` (7 tamaños RGBA `16..256px`), `artery-icon.svg`, `scripts/build-icon.ps1`, `scripts/embed-ico.py` (recurso PE `RT_ICON`/`RT_GROUP_ICON` incrustado en `dist/artery.exe`), `LoadImageW` + DWM Blood Press desde el frame 1 en `artery_wv2_winstyle.c`, y `packages/app/app_favicons.blood`.
  - Instalador por usuario **Inno Setup 6** (`scripts/installer/artery.iss`, `Artery-Setup-v0.7.0-win-x64.exe`, `PrivilegesRequired=lowest`) + `.zip` portátil + `SHA256SUMS.txt` en `.github/workflows/release.yml`, y metadatos de motor/reglas inicializados al arranque en `packages/app/main.blood`.
- **Design Lab HTML autocontenido (Issue #62):**
  - Tres prototipos interactivos offline en `docs/design-lab/` (`01-blood-press.html`, `02-arc-pulse.html`, `03-artery-kinetic.html`).

### Fixed
- **Scroll fluido y restauración instantánea en CEF (Issue #59):** pump Win32 dirigido por eventos (`WM_ARTERY_CEF_PUMP`, `WM_ARTERY_CEF_ARM_TIMER`, guarda de reentrada `g_in_pump`), `--enable-smooth-scrolling`, `--enable-gpu-rasterization`, ocultación total en `select_tab` cuando `idx < 0`, `HWND_TOP` + `RedrawWindow` + `SW_HIDE` inmediato en `close_tab` + pump `0 ms`, y `on_favicon_urlchange`.
- **Omnibox, paleta `Ctrl+K`, pestañas y cierre instantáneo (Issue #60):** `v.on_key` reubicado justo tras `v.field` en omnibox y paleta, clic por fila (`ConfirmIndex`), `loaded_tab_ids` + sincronización inmediata de URL/motor, selección de vecina adyacente y `select_tab` antes de `close_tab`, eliminación del `MemoryUsageTargetLevel = LOW` inmediato en WebView2, y umbrales Eco ajustados (`30s` suspend / `3min` discard).

### Verified
- `benchmarks/RESULTS.md` (**v0.7.0** vs Chrome `159.0.8154.113`, 2 corridas mediana, 14s): disco autocontenido **`374.62 MB`** (**`-29.6%`** vs Chrome `531.82 MB`); StartPage **`83.70 MB`** WS / **`79.89 MB`** Priv / **`1`** proc; **10 pestañas** CEF **`496.58 MB`** WS (**`-65.3%`**), **`239.72 MB`** Priv (**`-69.6%`**, **`3.3×` menos**), CPU **`4,210.90 ms`** (**`3.1×` menos** que Chrome `13,085.95 ms`), **`7.8×` menos Read Ops**, **`5.2×` menos Write Ops** y **`7`** procs vs **`21.5`**.
- `blood check`, `blood lint` (`exit 0`), `blood test` (`168/168`), `bun run check:all` (`exit 0`, Living Docs ALL 5 PASSED, SkillScorer `100/100`), 100% archivos propios `< 300 LoC`, icono embebido (`ExtractIconExW count: 2`), 6 capturas HiDPI en vivo verificadas (`Dark`, `Light`, `Hemo Night`, `Ajustes`, `Novedades`, `web-live` `blood-lang.org`), y smoke tests CEF y WebView2 en `exit 0`.

## [0.6.0] - 2026-12-25

### Added
- **Microoptimizaciones nativas de CPU en CEF (Issue #54):**
  - Loop dirigido por eventos `external_message_pump = 1` + `cef_browser_process_handler_t.on_schedule_message_pump_work` (`artery.cef_win.needs_pump()`), cola diferida de cierre `close_pending_mask` fuera de `on_after_created` (corrigiendo el `0xc0000005` en descarte multi-pestaña), `poll_dur = 100 ms` y `set_idle_wait_ms(100)` en `packages/app/main.blood`.
  - Ruta rápida `O(1)` sin allocs en `rrh_on_before_load` con caché `page_host`/`host_allowlisted` por pestaña bajo `SRWLOCK tab_lock`, silencio Fase 1 (`set_audio_muted(1)` + `was_hidden(1)`), `--enable-features=IntensiveWakeUpThrottling` y retiro de `--js-flags=--optimize-for-size` para evitar sobrecarga JIT/GC en V8.
- **Sistema de diseño nativo Arc/Zen en Blood GPU (Issue #55):**
  - 20 iconos vectoriales Lucide-style en `assets/icons/*.svg` tintados y rasterizados a `32×32` (2× HiDPI) vía `pkg/svg` en `packages/app/app_icons.blood` (sin dependencias web ni `caps` en `chrome_ui`).
  - `chrome_primitives.blood`, `chrome_icons.blood`, `chrome_sidebar_dock.blood` y `chrome_shell_view.blood` usando `Squircle`, `Capsule`, `ui.Gradient`, `ui.GlassRim`, sombras GPU y `ui.motion.Spring` (`.Snap` 0 ms en `Command Palette`).
  - Enriquecimiento de los 3 temas (`Editorial Dark`, `Editorial Light`, `Hemo Night`), control segmentado de espacios, mosaicos de fijadas, dock inferior minimalista de 1 fila, toggles cápsula, `Ajustes` con scroll y marco `VIEWPORT_INSET = 6.0` alineado con `compute_physical_metrics_inset`.
- **Integración, benchmarks 3-vías y fix DWM DirectComposition (Issue #56):**
  - Contenedores `WS_POPUP` propios (`artery_cef_host.c` y `artery_wv2_host.c`) componiendo el viewport web por encima de la superficie `WS_EX_NOREDIRECTIONBITMAP` de Blood tanto en CEF como en WebView2; `APP_VERSION=0.6.0` y **ADR-12** en `architecture.md`.
  - `benchmarks/RESULTS.md` (**v0.6.0** vs v0.5.0): **5 pestañas** CEF CPU `5,367 → 4,586 ms` (**`-14.6%`**); **10 pestañas** CEF CPU `4,023 → 3,516 ms` (**`-12.6%`**, **`3.3×` menos que Chrome `11,609 ms`**), RAM Priv **`199.75 MB`** (**`-75.5%` vs Chrome `814.54 MB`**), Read/Write Ops **`-11.9% / -18.8%`**, disco autocontenido **`374.25 MB`** (**`-29.6%` vs Chrome**).

### Verified
- **W3-reviewer-v060:** **APPROVE** (`119/119` archivos propios `< 300 LoC`, `caps: []` en `core`, los 10 slices y los 3 adaptadores FFI, orden de locks `tab_lock -> g_bl_lock`, 20 SVGs limpios, Command Palette `.Snap` 0 ms).
- **W2-walker-v060:** **PASS** visual tras el fix `WS_POPUP` (`blood test` `156/156`, `blood lint` `exit 0`, `bun run check:all` `100/100`, `--fresh` con `0` procesos hijos, capturas HiDPI verificadas en `Editorial Dark`, `Editorial Light`, `Hemo Night`, `Ajustes`, y `blood-lang.org` real visible en CEF y WebView2).

## [0.5.0] - 2026-12-25

### Added
- **Adaptador CEF Minimal precompilado (PR #52, Issue #49):**
  - `scripts/fetch-cef.ps1` descarga con verificación SHA-1 Spotify CEF Minimal `158.0.7+g8900448+chromium-158.0.8127.108`, prepara `dist/cef/` (`367.02 MB`, omitiendo `bootstrap*.exe`) y compila `dist/cef/artery_cef_sub.exe` (`88.5 KB`) con `clang`.
  - `packages/adapters/cef_win` (`caps: []`, C23 C API pura, `LoadLibraryExW` dinámico de `libcef.dll` sin `libcef.lib` en tiempo de enlace, `CEF_RUNTIME_STYLE_ALLOY`, bloqueador `O(log N)` y pool de 16 pestañas).
  - Extensión de `packages/core/ports.blood` con `RuntimeMode.CefMinimal` y `EngineChoice { Auto, Cef, WebView2 }`.
- **Despacho dual-engine, UI v0.5.0 y ADR-11 (Issue #50):**
  - `packages/app/app_engine.blood` + flag `--engine cef|webview2|auto`, caché aislada `%LOCALAPPDATA%\Artery\CEF`, polling adaptativo (`16ms`/`32ms` CEF/`80ms`) y cierre limpio CEF (`ls_do_close` + `pump_shutdown_step` sin `FreeLibrary`).
  - Etiqueta dinámica de motor en `Ajustes` y en la tarjeta Acerca de, `APP_VERSION=0.5.0` y **ADR-11** en `architecture.md`.
- **Benchmarks imparciales 3 vías (`Artery CEF` vs `Artery WebView2` vs `Chrome`, Issue #51):**
  - `benchmarks/RESULTS.md`: disco 100% autocontenido **`374.01 MB`** (`-29.7%` vs Chrome `531.82 MB`, `-47.4%` vs WebView2 `710.74 MB`); en **10 pestañas**, Artery CEF usa **`276.12 MB` WS / `205.40 MB` Priv / `4,023 ms` CPU / `5` procesos** frente a Chrome **`1,428.40 MB` WS / `806.36 MB` Priv / `11,594 ms` CPU / `21` procesos** (**`-80.7%` RAM / `-1,152 MB`**, `2.9×` menos CPU, `6.7×` menos Read Ops).

### Verified
- **W3-reviewer-v050:** **APPROVE** (`112/112` archivos propios `< 275 LoC`, `caps: []` en `core`, los 10 slices y los 3 adaptadores FFI, `ffi:` aislado, `0` binarios/secretos en git).
- **W2-walker-v050:** **PASS** (`152/152` tests Blood, `bun run check:all` `100/100`, `--engine cef` y `--engine webview2` `smoke=pass` con `blocklist_rules=3571`, `--fresh` `0` procesos hijos, capturas visuales verificadas).

## [0.4.0] - 2026-12-25

### Added
- **Hibernación de pestañas en 2 fases y bloqueador compilado `O(log N)` (PR #47, Issue #44):**
  - Extensión de `service WebEngine` (`discard_tab`, `load_blocklist`, `set_allowlisted_host`), estado `TabItem.discarded` con despertar automático al seleccionar pestaña/workspace y `PRAGMA cache_size=-2000` en `store_sqlite`.
  - `packages/features/memory_guard` con `collect_tabs_to_discard` (inactividad + LRU `max_live_tabs`), `discard_all_background` y allowlist por sitio.
  - `c/artery_wv2_blocklist.c` (`bsearch` `O(log N)` bajo `SRWLOCK` sobre `assets/blocklist/trackers.txt`, `3,571` dominios), `artery_wv2_discard_tab` y **ADR-10** en `architecture.md`.
- **Cableado UI, `dist/` adelgazado y build `--opt z --lto thin` (Issue #45):**
  - `DiscardInactiveTabs` en `command_palette`, indicador `zzz ·` en sidebar para pestañas hibernadas, botón `Hibernar inactivas` y pausa por sitio en `Ajustes`, flags `--multi-tab` / `--max-live-tabs` y `APP_VERSION=0.4.0`.
  - Build `blood build --release --opt z --lto thin`: `artery.exe` **`5.64 MB`** (`-21.2%`), `dist/assets/` **`0.93 MB`** (sin `AlloVariable.ttf`) y `dist/runtime/` **`703.75 MB`** (`-38.4%` vs `1,142.99 MB` del sistema).
- **Benchmarks multi-pestaña `0 / 1 / 5 / 10` (Issue #46):**
  - `benchmarks/RESULTS.md`: en **10 pestañas reales**, Artery `v0.4.0` usa **`458.16 MB` WS / `2,742 ms` CPU / `8` procesos** frente a Google Chrome `159` (**`1,452.24 MB` WS / `11,578 ms` CPU / `22` procesos** — **`-994 MB` / `-68.5%` RAM y `4.2×` menos CPU**).

### Verified
- **W3-reviewer-v040:** **APPROVE** (`102/102` archivos propios `< 265 LoC`, `caps: []` en `core` y los 10 slices, `ffi:` aislado, `3,571` dominios válidos, `dist/` ignorado en git).
- **W2-walker-v040:** **PASS** (`146/146` tests Blood, `bun run check:all` `100/100`, `blocklist_rules=3571`, `runtime_mode=standalone`, `--fresh` con `0` procesos hijos, hibernación `zzz ·` verificada en `walk_v040_hibernated.png` y bloqueo real en `blood-lang.org` en `walk_v040_settings.png`).

## [0.3.2] - 2026-12-25

### Added
- **Gobernador de memoria y motor WebView2 optimizado (PR #42, Issue #39):**
  - Slice `packages/features/memory_guard` (`caps: []`) con perfiles `Eco`/`Balanceado`, suspensión de pestañas inactivas y filtro de 18 dominios rastreadores.
  - `ICoreWebView2EnvironmentOptions` (flags Eco/Balanceado), `TrySuspend`/`Resume`, `MemoryUsageTargetLevel`, bloqueo HTTP `204` vía `WebResourceRequested`, `FreeConsole` y autodetección de runtime autocontenido.
- **Arranque lazy, tarjeta Rendimiento y Chromium autocontenido (Issue #40):**
  - Arranque lazy de WebView2 (`0` procesos `msedgewebview2.exe` en StartPage con `--fresh`), polling adaptativo (`16ms`/`80ms`), build `--release --opt 2` y empaquetador `scripts/bundle-runtime.ps1` (`dist/runtime/` adelgazado `752.99 MB`, `-34.1%` vs sistema).
  - Tarjeta **Rendimiento** en `Ajustes`, división de `chrome_changelog_view.blood` sin backticks literales y bump `APP_VERSION` a `0.3.2`.
- **Benchmarks imparciales completos (Issue #41):**
  - `benchmarks/RESULTS.md` midiendo Disco (con `dist/runtime/`), 1.ª Ventana (`ms`), RAM WS + Private, CPU (`ms` + `%`), I/O (`Read/Write Ops` y `MB`), procesos e hilos frente a Google Chrome `159`.

## [0.3.1] - 2026-12-25

### Added
- **Actualizaciones con GitHub, puerto `ReleaseGateway` y marca Victor Engineer (PR #37, Issues #33 y #34):**
  - Puerto hexagonal `ReleaseGateway` en `packages/core/release_ports.blood` y slice `packages/features/releases` (`caps: []`) con SemVer, parser de `CHANGELOG.md` y máquina de estados `UpdateStatus`.
  - Adaptador aislado `packages/adapters/github_updates_win` (`WinHTTP/Schannel` HTTPS + `CNG bcrypt.dll` SHA-256, cero `pkg/tls`) con `scripts/apply-update.ps1` (reemplazo atómico y rollback `.bak`) y workflow `.github/workflows/release.yml` para `windows-latest`.
  - Activos oficiales dual-theme de **Victor Engineer** en `assets/brand/` (`ve-logo-dark.argz`, `ve-logo-light.argz`, `ve-isotipo-red.argz`, `ve-isotipo-red.png` y 3 SVGs), **ADR-08** en `architecture.md` y tokens de marca en `design_system.md`.
- **Ajustes/Acerca de, panel Novedades y cableado GPU (Issue #35):**
  - Comandos `OpenSettings`, `OpenChangelog` y `CheckUpdates` en `command_palette`.
  - Panel `Ajustes` con logotipo horizontal dual-theme automático (`Editorial Dark`/`Hemo Night` vs `Editorial Light`), selector de 3 temas, controles de barra lateral/compacto y tarjeta de actualizaciones GitHub.
  - Panel scrollable `Novedades` leyendo `CHANGELOG.md` local más banner de release remoto disponible, botón `Ajustes` con indicador de actualización en sidebar y pie de marca con isotipo `VE` en StartPage.
  - Carga de texturas GPU `.argz` (`ARIG` + GZip RGBA8) vía `ui.Window.upload_image` en `packages/app/app_brand.blood` y flags `--open-settings` / `--open-changelog`.
- **Harness de benchmarks reproducible (Issue #36):**
  - `benchmarks/run-benchmarks.ps1` y `benchmarks/RESULTS.md` midiendo Artery `v0.3.1` (`10.55 MB` disco propio, `432.17 MB` RAM mediana) frente a Google Chrome `159` (`531.82 MB` disco, `591.38 MB` RAM mediana; Edge no instalado en este host).

### Verified
- Auditoría **W3-reviewer-v031**: **APPROVE** — `91/91` archivos propios `< 300 LoC`, `caps: []` en `core` y los 9 slices, `ffi:` aislado únicamente en `webview2_win` y `github_updates_win`, `0` `pkg/tls` / `std.crypto` / `std.Unsafe`, `0` binarios/secretos en git.
- Walk en vivo **W2-walker-v031**: **PASS** — `blood check/lint/test` (`125/125` passed), `bun run check:all` (`exit 0`, SkillScorer `100/100`, `152 pass`), `--smoke-test "https://blood-lang.org"` (`exit 0`, `brand_uploaded=true`, `smoke=pass`), y 4 capturas HiDPI (`2560x1600`) confirmando ambos logos dual-theme, panel `Novedades` e isotipo `VE` en StartPage.

## [0.3.0] - 2026-12-25

### Added
- **Contratos hexagonales v0.3.0, ADR-06/ADR-07 y hoja de ruta v0.4.0 (PR #27, Issue #20):**
  - Extensión de puertos en `packages/core` (`store_ports`, `import_ports`, `ThemeId`, `EngineEvent.Accelerator`, `WebEngine` multi-pestaña).
  - Decisión **ADR-06** (`pkg/sql` + `pkg/bsqlite` WAL puro en Blood), **ADR-07** (invariante Z-order de overlays y pool de 16 controladores WebView2), `design_system.md` (3 temas) y sección `Hoja de Ruta v0.4.0`.
- **Productividad, sugerencias y dominio de datos (PR #28, Issue #24):**
  - Slices VSA (`caps: []`, `< 211 LoC`) para `command_palette`, `history`, `bookmarks`, `importer` y sugerencias en `omnibox` (`Bang` + marcador + historial).
- **Pestañas laterales Zen, Workspaces y WebView2 multi-pestaña (PR #29, Issue #23):**
  - Slice `packages/features/tabs` (espacios `Personal`/`Trabajo`, pestañas verticales/fijadas, modo compacto) y refactor de `packages/adapters/webview2_win` con pool de 16 controladores y `add_AcceleratorKeyPressed`.
- **UI GPU v0.3.0 con 3 temas y overlays nativos (PR #30, Issue #25):**
  - Barra superior v3, modo compacto (`6px`), barra lateral Zen (`240px`), temas `Editorial Dark`, `Editorial Light` y `Hemo Night`, y overlays/paneles en `packages/features/chrome_ui`.
- **Persistencia SQLite WAL pura en Blood e importador 1-clic (PR #31, Issues #21 y #22):**
  - Adaptador `packages/adapters/store_sqlite` (`pkg/bsqlite` WAL, `allow_ffi: false`, guardado transaccional) y `packages/adapters/browser_import_win` (escaneo Chrome/Edge, copia temporal segura de `History`/`-wal`/`-shm` e importación `Bookmarks` JSON).
- **Cableado completo `packages/app` y compilación `dist/artery.exe` (Issue #26):**
  - División modular de `packages/app` en 7 archivos (`< 240 LoC`: `package.blood`, `cli.blood`, `app_state.blood`, `app_storage.blood`, `app_wiring.blood`, `main.blood`, `app_tests.blood`), cableado de aceleradores, invariante ADR-07, flags CLI (`--theme`, `--compact`, `--no-sidebar`, `--url`, `--smoke-test`) y binario `dist/artery.exe` (`6.97 MiB`) con `bsqlite` WAL embebido.

### Verified
- Auditoría **W3-reviewer-v03** (`feat/issue-26-app` @ `4c10287`): **APPROVE** — 75 archivos fuente propios (`.blood`, `.c`, `.h`) `< 300 LoC`, `caps: []` en los 10 paquetes core/feature/webview2, bloque `ffi:` único en `packages/adapters/webview2_win/package.blood`, `0` `std.Unsafe` y `0` binarios/videos filtrados en git.
- Verificación **W2-walker-v03** (`feat/issue-26-app` @ `4c10287`): **PASS** — `blood check/lint/test` (`104/104` passed), `bun run check:all` (`exit 0`, SkillScorer `100/100`, `152 pass`), smoke tests reales (`https://blood-lang.org` y `!gh blood`, `exit 0`), persistencia confirmada en `%LOCALAPPDATA%\Artery\artery.db` (`32,768` bytes) y restauración de sesión verificada en capturas HiDPI (`Editorial Dark` y `Hemo Night`).

## [0.2.0] - 2026-12-25

### Added
- **Barra de título oscura, icono procedural y atajos de navegación (`packages/adapters/webview2_win`, `packages/features/chrome_ui`, `packages/app`, PR #17, Issue #13, `95195a7`):**
  - `artery_wv2_winstyle.c`: carga dinámica de `dwmapi.dll` (`DwmSetWindowAttribute`) para barra de título oscura inmersiva (`#0f1216` fondo, `#dee2e7` texto, `#272a31` borde), iconos procedurales ARGB (32×32 y 16×16) con el pulso **Artery** (`#ff4057`), `artery_wv2_destroy_icons()` en `shutdown`, `artery_wv2_focus_host()` y guarda `hwnd == 0` / `IsWindow`.
  - Atajos de teclado integrados: `Ctrl+L` (foco en Omnibox vía `focus_host`), `Alt+Left` / `Alt+Right` (Atrás / Adelante), `F5` / `Ctrl+R` (Recargar) y `Alt+Home` (Inicio), con cobertura en `chrome_ui_tests.blood` y `webview2_tests.blood`.
  - Enlace de `gdi32` en `packages/adapters/webview2_win/package.blood` para la generación de bitmaps GDI de iconos.
- **Search Bangs en Omnibox (`packages/features/omnibox`, PR #18, Issue #16, `90e08b9`):**
  - Soporte de atajos `!g`, `!ddg`, `!gh`, `!yt`, `!w`, `!mdn`, `!rs` y `!bl` en `omnibox_bangs.blood` y `omnibox_model.blood`, con coincidencia exacta en minúsculas por frontera de espacio en blanco ASCII, navegación a la URL base cuando no hay término y codificación `percent_encode_query` UTF-8 RFC 3986.
  - Suite co-localizada `omnibox_bangs_tests.blood` (167 LoC) cubriendo contratos, happy path, falsos positivos y prueba basada en propiedades sobre separadores.
- **Evaluaciones arquitectónicas (DeepSeek):**
  - Revisión de propuestas UX de navegadores modernos y definición de estrategia en 3 capas para Google Sign-In/Sync como insumo de diseño para próximos milestones.

### Fixed
- **Delimitador de loopback en Omnibox (`packages/features/omnibox`, PR #15, Issue #14, `f680e1f`):**
  - `is_local_host` ahora exige límite exacto o `:` tras `127.0.0.1`, evitando que hosts similares como `127.0.0.1foo` o `127.0.0.10` reciban el esquema `http://`, con tests de regresión en `omnibox_tests.blood`.

## [0.1.0] - 2026-12-25

### Added
- **Paquetes MVP mergeados (PRs #7–#11):**
  - `packages/core` (**PR #7**, Issue #1, `e3b2b2e`): puertos hexagonales `service WebEngine` y `service BrowserChrome`, `ViewportRect`, `ChromeLayout` (con `sidebar_w: f32 = 0.0` reservado para pestañas laterales estilo Zen), `NavError`, `EngineEvent` y tests (`caps: []`).
  - `packages/adapters/webview2_win` (**PR #8**, Issue #3, `1177d7d`): adaptador FFI C23/COM (`artery_wv2.c`, `artery_wv2_com.c`, `artery_wv2_sys.c`, `artery_wv2.h`) con cola FIFO protegida por `SRWLOCK`, layer `WebEngine.WebView2` y headers `WebView2 SDK 1.0.4443.33` (`caps: []`, único bloque `ffi:` del workspace).
  - `packages/features/omnibox` (**PR #9**, Issue #2, `4a06d71`): clasificación URL (`http://`, `https://`, dominios, `localhost`/`127.0.0.1`), `artery://newtab` y búsquedas (Google / DuckDuckGo) con percent-encoding UTF-8 (`caps: []`).
  - `packages/features/navigation` (**PR #10**, Issue #4, `7386ed6`): máquina de estados `NavState` / `NavMsg` (`handle_msg`, `drain_engine_events`), mensajes de error en lenguaje claro y tests co-localizados con dobles en memoria `WebEngine.Memory` y `BrowserChrome.Memory` (`caps: []`).
  - `packages/features/chrome_ui` (**PR #11**, Issue #5, `4b24434`): interfaz nativa GPU (`pkg/ui` + Direct3D 12 + DirectWrite) con tema **Artery Blood Editorial**, barra superior de `52px` (`TOP_BAR_H`), Omnibox, indicador Artery Pulse, barra de carga de `2px`, franja de error y pantalla de inicio con 3 accesos rápidos (`Google`, `GitHub`, `Blood Lang`).
- **Tipografía Allo (SIL OFL 1.1):** archivos locales en `assets/fonts/` (`Allo-Regular.otf`, `Allo-Medium.otf`, `Allo-SemiBold.otf`, `Allo-Bold.otf`, `Allo-Oblique.otf`, `AlloVariable.ttf`, `OFL.txt`) y mapeo DirectWrite a slots de usuario `16`–`19`.
- **Arquitectura y gobernanza:** `workspace.blood` declarando el Monolito Modular (6 miembros tras registrar `packages/app` en Issue #6), Vertical Slice Architecture (VSA), Micro-MVC (`< 300 LoC` por archivo fuente), sistema de diseño `artifacts/architecture/design_system.md` y skills `blood`, `blood-anything` y `stack-blood` en `.agents/skills/`.

### Changed
- Se reemplaza la referencia preliminar a PRs #7–#11 de la plantilla heredada por la trazabilidad real de PRs #7–#11 de Artery.

## [2.0.0] - 2026-12-16

### Added
- Orquestación con **Orca CLI** y workers aislados en **OpenCode** (`opencode/deepseek-v4.1-flash-free`), con política de paralelismo dinámico (DAG Fan-Out) y ejecución Windows acelerada vía **fastsh** MCP.
- Skill `verify` y flujo obligatorio `Construir -> Walk en vivo [PASS | FAIL | NOT WALKABLE] -> PR -> Checks -> Merge`.
- Infraestructura nativa de GitHub: `.github/CODEOWNERS`, `.github/PULL_REQUEST_TEMPLATE.md`, `.github/ISSUE_TEMPLATE/slice.yml` y CI endurecido (`harness-ci.yml`).
- Modo `--changed` (fail-closed) en `.agents/scripts/validate_existing_artifacts.ts`.

### Changed
- Adopción de **Living Docs orgánicos (Opción B+C)** en Markdown estándar compatible con GitHub, Obsidian y Quartz (Mermaid permitido, enlaces relativos y `sync-docs.yml` automatizado).
- `score_rubric.ts` audita DOM sobre HTMLs reales y Living Docs orgánicos (`100/100` sin casillas Markdown falsas ni SDD rígido cuando no hay API HTTP).

### Removed
- Arnés bloqueante legacy (`antigravity-harness-core`, `circuit_breaker*`, `auto_heal*`, `distill_session*`, `pack_task*`, `worktree*`, `models.yaml`, `learned_heuristics.md` y diagramas HTML pesados).
- Artefactos delta en git (`task.md`, `implementation_plan.md`, `audit_report.md`) y los 9 esquemas rígidos de `artifact-standards`.
