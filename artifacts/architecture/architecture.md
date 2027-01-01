---
title: Arquitectura del Sistema — Artery
tipo: arquitectura
stack_pack: stack-blood
estado: activo
fecha: 2026-12-25
tags: [arquitectura, artery, blood, hexagonal, vsa, webview2]
---

# Arquitectura del Sistema

## Topología

Artery es un **Monolito Modular** gestionado por `workspace.blood` donde el compilador de Blood aplica límites de capacidad (`caps: []` en dominio) y aislamiento estricto de FFI (`ffi: Ffi { ... }` únicamente en el adaptador de WebView2).

- **Macro:** Monolito Modular (`packages/core`, `packages/features/*`, `packages/adapters/*`, `packages/app`).
- **Meso (VSA):** Cada capacidad vive en `packages/features/<slice>/` sin acoplamiento lateral entre slices independientes.
- **Micro-MVC:** Cada slice separa `*_model.blood`, `*_service.blood`, `*_controller.blood`, `*_view.blood` y `*_tests.blood` (`< 300 LoC` por archivo).
- **Hexagonal:** `artery.core` declara los puertos (`service WebEngine`, `service BrowserChrome`); `artery.webview2_win` provee el adaptador real (`layer WebEngine.WebView2`); los tests inyectan dobles en memoria (`provide { WebEngine.Memory }`).

```mermaid
flowchart TB
  App["packages/app (Composition Root)"] --> UI["packages/features/ui (pkg/ui GPU + Allo)"]
  App --> Nav["packages/features/navigation (caps: [])"]
  App --> WV2["packages/adapters/webview2_win (FFI C23 + COM)"]
  App --> CEF["packages/adapters/cef_win (FFI C23 + CEF C API)"]
  Nav --> Omni["packages/features/omnibox (caps: [])"]
  Nav --> Core["packages/core (Puertos WebEngine / BrowserChrome)"]
  Omni --> Core
  UI --> Nav
  UI --> Core
  Mem["packages/features/memory_guard (caps: [])"] --> Core
  Rel["packages/features/releases (caps: [])"] --> Core
  GH["packages/adapters/github_updates_win (WinHTTP + CNG)"] --> Core
  WV2 --> Core
  CEF --> Core
  WV2 --> Chromium["Edge WebView2 Runtime (dist/runtime o Evergreen)"]
  CEF --> CefBin["CEF Minimal 158.0.7 (dist/cef + artery_cef_sub.exe)"]
  GH --> GHApi["GitHub Releases API (HTTPS)"]
```

## Fronteras y ADRs

| Paquete | Capacidades | Responsabilidad | Contrato de Frontera |
| :--- | :--- | :--- | :--- |
| `packages/core` | `caps: []` | Puertos hexagonales y geometría de layout | `service WebEngine`, `service BrowserChrome`, `service ReleaseGateway`, `ChromeLayout`, `NavError`, `EngineEvent` |
| `packages/components` | `caps: []` | Kit visual puro reutilizable genérico (`<Msg>`) | Tokens **Blood Press**, `motion.blood`, `fx.blood`, `badge`, `button`, `controls`, `surface`, `media` |
| `packages/features/omnibox` | `caps: []` | Clasificación URL vs búsqueda y encoding UTF-8 | `resolve_input(raw, provider) -> OmniboxTarget` |
| `packages/features/navigation` | `caps: []` | Máquina de estados de navegación | `handle_msg(mut state, move msg) needs { WebEngine, BrowserChrome }` |
| `packages/features/releases` | `caps: []` | Versionado SemVer, parser de `CHANGELOG.md` y máquina de estados de actualización | `handle_msg(mut state, move msg) -> bool needs { ReleaseGateway }` |
| `packages/features/memory_guard` | `caps: []` | Gobernador puro de sueño de pestañas, intervalos de trim y lista de bloqueo de rastreadores | `collect_tabs_to_suspend`, `should_trim_idle`, `should_block_tracker_url` |
| `packages/features/ui` | `caps: []` (`ui` con `allow_ffi: true`) | Barra superior, pantalla de inicio y tema editorial | `draw_chrome(state, mut view)` con tokens de diseño y fuente **Allo** |
| `packages/adapters/webview2_win` | `caps: []`, `ffi` (`artery_wv2_*`) | Único puente C23 + COM hacia WebView2 | `layer WebEngine.WebView2` con cola FIFO `SRWLOCK` |
| `packages/adapters/cef_win` | `caps: []`, `ffi` (`artery_cef_*`) | Puente C23 dinámico hacia CEF Minimal (`libcef.dll`) | `layer WebEngine.Cef` con `artery_cef_sub.exe` |
| `packages/adapters/github_updates_win` | `caps: []`, `ffi` (`artery_gh_*`) | Consulta HTTPS de GitHub Releases, descarga verificada SHA-256 y lanzamiento de updater | `layer ReleaseGateway.GitHub` (WinHTTP/Schannel + CNG `bcrypt.dll`) |
| `packages/app` | `caps: [.Env, .Fs, .Stdio]` (`allow_ffi: true` en deps) | Composition root, bucle principal y empaquetado | `artery.exe` + `WebView2Loader.dll` + `assets/fonts/` + `assets/brand/` |

- **ADR-01 (Motor Chromium vía WebView2):** Se reutiliza Microsoft Edge WebView2 Runtime (`Chromium`) detrás de `service WebEngine` para obtener navegación web real, TLS auditado y JavaScript moderno sin compilar 100 GB de `chromium/chromium`. Cambiar a CEF en el futuro solo requiere un nuevo adaptador.
- **ADR-02 (UI nativa GPU en Blood `pkg/ui`):** La barra superior y la pantalla de inicio usan `pkg/ui` (Direct3D 12 + DirectWrite) para mantener la mayor superficie posible en Blood nativo, con ventana hija Win32 `WS_CHILD | WS_CLIPSIBLINGS` para WebView2 bajo `top_bar_h`.
- **ADR-03 (Reserva para pestañas laterales estilo Zen):** `ChromeLayout` incluye `sidebar_w: f32` (inicialmente `0.0`) para incorporar pestañas verticales en fases posteriores sin romper `viewport_for` ni los adaptadores.
- **ADR-04 (Living Docs orgánicos y deltas en GitHub):** `artifacts/` conserva únicamente documentación viva; tareas, PRs, Walk en vivo y releases se gestionan en GitHub.
- **ADR-05 (Política dinámica de versiones):** Los SDKs externos (WebView2, LLVM, Blood) se verifican siempre contra la última versión estable vigente antes de instalarlos o actualizarlos.
- **ADR-06 (Motor de base de datos local embebido — `pkg/sql` + `pkg/bsqlite` WAL):** La persistencia local de v0.3.0 se implementa sobre `pkg/sql` y `pkg/bsqlite` (SQLite 3 + modo WAL) en Blood puro. Esta elección se impone frente a dos alternativas evaluadas:
  - **PostgreSQL / `pgrust`:** exige demonio/servidor externo, empaquetado pesado y sobrecarga operativa innecesaria para un navegador de escritorio local-first.
  - **Turso / libSQL:** atractivo para sincronización edge y réplicas remotas, pero añade dependencias nativas/remotas externas que no se necesitan para el arranque local.
  - **`pkg/sql` + `pkg/bsqlite` (elegido):** 100% Blood puro, SQLite 3 + WAL, cero demonio de servidor y capacidad de leer directamente el archivo `History` de Chrome/Edge durante la importación local.
  - **Portabilidad hexagonal:** el dominio solo conoce los puertos `HistoryStore`, `BookmarkStore` y `WorkspaceStore`, mientras que el adaptador habla contra la abstracción `sql.Db`. Migrar o sumar sincronización con un futuro adaptador `sql.pg` o Turso/libSQL no altera ni los slices ni la UI.
- **ADR-07 (Invariante Z-order de overlays GPU y pool multi-controlador WebView2):** La superficie web hija (HWND Win32) nunca se renderiza por encima de un overlay nativo dibujado por `pkg/ui`. El adaptador respeta el invariante `mode is .Web && overlay is .None` para mostrar WebView2; al abrir cualquier overlay GPU (Command Palette, historial, marcadores, ajustes o importador), el contenedor web se oculta y la UI GPU ocupa todo el viewport. Además, el pool multi-controlador mantiene hasta **16 controladores de pestaña** compartiendo una única `ICoreWebView2Environment`, reduciendo memoria y tiempo de arranque al cambiar de pestaña.
- **ADR-08 (Distribución vía GitHub Releases, auto-update WinHTTP/Schannel + CNG y texturas `.argz`):** Las actualizaciones de Artery en Windows se consultan y descargan exclusivamente contra HTTPS usando **WinHTTP/Schannel** nativo del sistema operativo y verificación **SHA-256** mediante Windows **CNG (`bcrypt.dll`)** en `packages/adapters/github_updates_win`, evitando `pkg/tls` y `std.crypto`. El reemplazo de binarios bloqueados en Windows se ejecuta de forma atómica fuera de proceso con `scripts/apply-update.ps1` (staging + respaldos `.bak` + rollback automático). La identidad visual **Victor Engineer** se empaqueta en texturas GPU `.argz` (cabecera `ARIG` + `u32 LE` ancho/alto + RGBA8 *straight-alpha* comprimido con GZip) en `assets/brand/`.
- **ADR-09 (Gobernador de Memoria, Runtime Autocontenido `dist/runtime/` y Análisis de Sustitución Chromium → Blood):** Para reducir consumo sin sacrificar compatibilidad web ni seguridad TLS, Artery v0.3.2 añade `packages/features/memory_guard` (`caps: []`), `ICoreWebView2EnvironmentOptions` (perfil `Eco` vs `Balanced`), suspensión real (`ICoreWebView2_3_TrySuspend`/`Resume` + `ICoreWebView2_19_put_MemoryUsageTargetLevel`), filtrado nativo de 18 dominios rastreadores (`HTTP 204`), `FreeConsole` y detección automática de runtime autocontenido (`ARTERY_RUNTIME_DIR`, `<exe_dir>\runtime`, `dist\runtime`).

  **Desglose real medido (`v0.3.1`, `https://example.com`, 5s):**

  | Navegador | Working Set (WS) | Private Bytes | Procesos | Desglose principal |
  | :--- | ---: | ---: | ---: | :--- |
  | **Artery `v0.3.1`** | **429.29 MB** | **264.09 MB** | **8** | `artery.exe` `87.05 MB`, `conhost.exe` `10.56 MB`, `Browser Main` `120.78 MB`, `gpu-process` `73.05 MB` WS / `107.61 MB` Priv, `NetworkService` `45.07 MB`, `StorageService` `22.76 MB`, `crashpad-handler` `13.24 MB`, `1 renderer` `56.78 MB` |
  | **Google Chrome** | **591.29 MB** | **435.78 MB** | **11** | Incluye `6 renderers` = `292.10 MB` WS |

  **Componentes de Chromium sustituibles en Blood vs no sustituibles:**

  | Componente | Estado en Artery | Motivo técnico |
  | :--- | :--- | :--- |
  | Chrome UI (barra, sidebar, overlays) | Sustituido en Blood | Renderizado GPU nativo vía `pkg/ui` |
  | Historial, marcadores y sesión | Sustituido en Blood | SQLite 3 + WAL en `pkg/bsqlite` |
  | Command Palette y sugerencias | Sustituido en Blood | Dominio puro sin IPC hacia Chromium |
  | Filtro de rastreadores | Sustituido en Blood / hook 204 | Lista de 18 dominios en `memory_guard` + `WebResourceRequested` |
  | Gobernador de suspensión de pestañas | Sustituido en Blood | Política `Eco`/`Balanced` en `memory_guard` + `TrySuspend` |
  | Updater y verificación SHA-256 | Sustituido en Blood + Win32 | `WinHTTP/Schannel` + `CNG` (`bcrypt.dll`) |
  | Eliminación de `conhost.exe` | Sustituido en adaptador Win32 | `FreeConsole()` al arranque GUI (`-10.56 MB`) |
  | Motor Blink / CSS / Layout / Canvas / DOM | No sustituible en Blood `v0.0.30` | Millones de LoC de especificación web en evolución |
  | V8 / Wasm JIT | No sustituible en Blood `v0.0.30` | Requiere compilador JIT tierizado y GC generacional maduro |
  | Proceso GPU / DirectComposition / WebGL / Video | No sustituible en Blood `v0.0.30` | Sandbox gráfico ANGLE/Dawn/codecs hardware |
  | TLS / HTTP2 / HTTP3 del renderer | No sustituible en Blood `v0.0.30` | Sandbox de red Chromium; `pkg/tls` no está auditado para navegación pública |

  **Runtime autocontenido `dist/runtime/`:** adelgazado frente a los `1,142.99 MB` de EdgeWebView del sistema excluyendo/recortando `ResiliencyLinks`, `WidevineCdm`, `onnxruntime.dll`, `mip_core_gn.dll`, `oneauth.dll` y limitando `Locales` a `es`, `es-419` y `en-US`, con fallback transparente a Evergreen del sistema cuando `dist/runtime/` no existe.

- **ADR-10 (Hibernación de Pestañas en 2 Fases a `0 MB` y Bloqueador Compilado `O(log N)`):** Para eliminar el residuo de memoria de pestañas inactivas y escalar el filtrado de rastreadores sin degradar latencia de red, Artery v0.4.0 introduce:
  - **Fase 1 (Suspensión tibia):** `collect_tabs_to_suspend` aplica `ICoreWebView2_3_TrySuspend` y `ICoreWebView2_19_put_MemoryUsageTargetLevel(LOW)` sobre pestañas en segundo plano tras `ECO_IDLE_TICKS` / `BALANCED_IDLE_TICKS`, conservando el proceso renderer vivo para reactivación instantánea.
  - **Fase 2 (Descarte duro a `0 MB`):** `collect_tabs_to_discard` ejecuta `WebEngine.discard_tab(tab_id)` tras `ECO_DISCARD_IDLE_TICKS` (`150` ticks) / `BALANCED_DISCARD_IDLE_TICKS` (`900` ticks) o cuando las pestañas vivas superan `effective_max_live_tabs` (`ECO_MAX_LIVE_TABS = 3`, `BALANCED_MAX_LIVE_TABS = 6` o `max_live_override`), desalojando en orden LRU por `last_active_tick`. El adaptador invoca `artery_wv2_close_slot(slot)` (cerrando `ICoreWebView2Controller`, liberando handlers/webview y destruyendo el `HWND` hijo) para recuperar el 100% de la RAM del renderer. La pestaña activa y las fijadas (`pinned`) están protegidas en ambas fases y en `discard_all_background`; seleccionar una pestaña descartada (`SelectTab`, `SelectWorkspace`, `NextWorkspace`) limpia `discarded = false` automáticamente.
  - **Bloqueador ordenado `O(log N)` y lista permitida por sitio:** `c/artery_wv2_blocklist.c` parsea `assets/blocklist/trackers.txt` (`3,571` dominios únicos en minúsculas) mediante `artery_wv2_load_blocklist`, ordenando y deduplicando con `qsort` (`strcmp`) bajo `SRWLOCK`, y resuelve coincidencias exactas o de sufijo padre con `bsearch` (`O(log N)`). Si la tabla externa está vacía, mantiene fallback a la lista integrada de 18 dominios. `artery_wv2_set_allowlisted_host` administra hasta `64` sitios permitidos evaluados contra `ICoreWebView2_get_Source(sender, &page_uri)` en `wrr_invoke`.

- **ADR-11 (Motor Dual CEF Minimal Precompilado vía C API + WebView2 Fallback):** Para reducir el tamaño distribuido y ganar control directo sobre el ciclo de vida del motor Chromium sin compilar `chromium/chromium`, Artery v0.5.0 incorpora `packages/adapters/cef_win` junto con WebView2 bajo despacho dinámico (`WebEngine.Dispatch(use_cef)`):
  - **Huella medida de runtime:** CEF minimal `158.0.7` (`dist/cef/`) ocupa **367.02 MB**, lo que representa **-31.0%** frente a Google Chrome (`531.82 MB`) y **-47.8%** frente a WebView2 standalone (`703.75 MB`).
  - **Carga dinámica y helper aislado:** `libcef.dll` se resuelve en tiempo de ejecución mediante `LoadLibraryExW` sin enlazado estático obligatorio, permitiendo operar con o sin `dist/cef/`. Los subprocesos de Chromium ejecutan el ejecutable liviano `artery_cef_sub.exe` (`88.5 KB`).
  - **Estilo Alloy y bombeo no bloqueante:** las vistas de pestaña usan `CEF_RUNTIME_STYLE_ALLOY` embebidas como `HWND` hijo bajo la UI GPU en Blood; `artery_cef_pump()` ejecuta trabajo del bucle de mensajes en cada `PollTick` (`32 ms` en navegación activa/estable con CEF, `16 ms` en smoke-test/carga).
  - **Selección en runtime:** `--engine cef|webview2|auto` (`--engine=...`) controla `EngineChoice` (`Auto` selecciona CEF cuando `dist/cef/` está disponible y cae limpiamente a WebView2 si falta), con cachés separados en `%LOCALAPPDATA%\Artery\CEF` y `%LOCALAPPDATA%\Artery\WebView2`.

- **ADR-12 (CEF `external_message_pump` por Demanda, Bloqueador `O(1)` y UI Nativa Arc/Zen v0.6.0):** Para bajar el CPU de CEF sin perder estabilidad en ventanas Alloy ni introducir HTML/JS/React:
  - **Loop dirigido por eventos (`external_message_pump = 1`):** mantiene `TID_UI` en el hilo principal de Blood (eliminando el `0xc0000005` y thrashing Win32 observado con `multi_threaded_message_loop = 1` al parentar HWNDs Alloy) y programa `cef_do_message_loop_work()` bajo demanda vía `cef_browser_process_handler_t.on_schedule_message_pump_work` (`artery.cef_win.needs_pump()`). En reposo, Blood duerme con `poll_dur = 100 ms` y `set_idle_wait_ms(100)`. Las pestañas descartadas durante `creating=1` usan una cola diferida (`close_pending_mask`) drenada fuera de `on_after_created`.
  - **Ruta rápida `O(1)` sin allocs en `rrh_on_before_load`:** cada pestaña cachea `page_host` y `host_allowlisted` bajo `SRWLOCK tab_lock` al navegar (`disp_on_address` / `set_allowlisted_host`), evitando `frame->get_url()` y liberaciones UTF-16 en cada subrecurso. En Fase 1 se llama a `set_audio_muted(1)` + `was_hidden(1)`, se activa `--enable-features=IntensiveWakeUpThrottling` y se retira `--js-flags=--optimize-for-size` para evitar sobrecarga JIT/GC en V8.
  - **Sistema Arc/Zen nativo en Blood GPU:** `packages/features/ui/chrome_primitives.blood` aprovecha `Squircle`, `Capsule`, `ui.Gradient`, `ui.GlassRim`, sombras GPU, `ui.motion.Spring` (`0 ms` `.Snap` en `Command Palette`), toggles nativos, dock inferior de 1 fila y marco de viewport `VIEWPORT_INSET = 6.0` alineado con `compute_physical_metrics_inset`. Los 20 iconos vectoriales de `assets/icons/*.svg` se tintan y rasterizan a `48×48` vía `pkg/svg` en `packages/app/app_icons.blood`, manteniendo `caps: []` en `artery.ui`.
  - **Host `WS_POPUP` propio sobre DirectComposition:** dado que la ventana de Blood usa `WS_EX_NOREDIRECTIONBITMAP` (el swapchain DXGI se compone sobre hijos `WS_CHILD`), tanto `artery_cef_host.c` como `artery_wv2_host.c` crean un contenedor `WS_POPUP` (`WS_EX_TOOLWINDOW`) propiedad de `parent_hwnd` y sincronizan su rectángulo de pantalla en `WM_MOVE`/`WM_SIZE`/`WM_WINDOWPOSCHANGED`/`WM_SHOWWINDOW`/`WM_ACTIVATE`, restaurando el `WNDPROC` al destruir. Así las páginas web reales en CEF y WebView2 se renderizan nítidamente dentro del marco `VIEWPORT_INSET = 6.0`.

- **ADR-13 (Paquete `packages/components`, Blood Press × Arc Pulse UX, Pump CEF Win32 e Instalador Inno Setup 6 — v0.7.0):**
  - **Extracción de `packages/components` (`artery.components`, `caps: []`):** separa primitivas visuales genéricas (`<Msg>`) del dominio de `artery.ui` (`tokens`, `motion`, `fx`, `media`, `badge`, `button`, `controls`, `surface`), permitiendo iteración estética sin acoplar slices de navegación ni pestañas.
  - **Fusión Blood Press × Arc Pulse UX en GPU nativa:** adopta la paleta editorial plana de **Blood Press** (`#090909` / `#e3e1dd` / `#ff2542`, bordes `1px`, radio `2px`, `VIEWPORT_INSET = 0.0`, cero halos difusos) junto con la mecánica de **Arc Pulse** (toggle de sidebar junto al logo `ARTERY` que aparece en topbar solo al colapsar, 2 fijadas grandes, `v.shared` para píldoras deslizantes, `v.hover_within` para dock amplificador, `ui.canvas.Drift` en `pulse_dot`/`loading_beam` y toasts flotantes `overlay: true, blocks_input: false`).
  - **Pump Win32 dirigido por eventos y retorno instantáneo (`cef_win`):** `WM_ARTERY_CEF_PUMP` / `WM_ARTERY_CEF_ARM_TIMER` con guarda de reentrada `g_in_pump`, `--enable-smooth-scrolling`, `--enable-gpu-rasterization`, ocultación total en `select_tab` (`idx < 0`), `HWND_TOP` + `RedrawWindow` + `SW_HIDE` inmediato en `close_tab` y `on_favicon_urlchange`. En `artery.ui`, `v.on_key(.Enter, ...)` se coloca inmediatamente tras cada `v.field` (`omnibox`, StartPage y `Ctrl+K`) para sincronización fiable de teclado.
  - **Identidad Windows e instalador doble clic:** `assets/brand/artery.ico` (7 tamaños RGBA `16..256px`) se embebe en `dist/artery.exe` vía recurso PE `RT_ICON`/`RT_GROUP_ICON` (`scripts/embed-ico.py`) y se carga desde el frame 1 con `LoadImageW` y colores DWM Blood Press. `.github/workflows/release.yml` compila en `windows-latest` un instalador por usuario **Inno Setup 6** (`scripts/installer/artery.iss`, `PrivilegesRequired=lowest`, `Artery-Setup-vX.Y.Z-win-x64.exe`), un `.zip` portátil y `SHA256SUMS.txt`.

- **ADR-14 (Extract-Ready 3-Layer `packages/components`, `design-taste-enterprise` y Blood CI — v0.8.0):**
  - **Saneamiento del repositorio público:** `.agents/`, `AGENTS.md` y el scaffolding Bun heredado (`src/`, `package.json`, `bun.lock`, `bunfig.toml`) salen de Git; `.github/workflows/harness-ci.yml` pasa a **`Blood CI`** nativo (`windows-latest`: `blood pkg fetch`, `check`, `lint`, `test`, gate `< 300 LoC` y gate de frontera *Extract-Ready* sobre `packages/components/`).
  - **Separación en 3 capas dentro del monorepo (*Extract-Ready*):** se decide mantener `packages/components/` dentro de Artery hasta que exista un segundo consumidor en Blood, evitando doble `package.lock` mientras `pkg/ui` evoluciona, pero aplicando reglas estrictas de librería independiente (`caps: []`, cero imports de `artery.core`/`artery.ui`, cero constantes de navegador, `DesignTheme` genérico). Capa 1 (`headless.blood`: `MotionPolicy`, `ClosingState`, `RovingFocus`, `SelectionState`, `HoldConfirm` `900ms`) → Capa 2 (`tokens.blood`, `contrast.blood`, `motion.blood`, `fx.blood`, `media.blood`, `badge.blood`, `button.blood`, `controls.blood`, `surface.blood`) → Capa 3 (`artery.ui`).
  - **Accesibilidad estructural y física (`design-taste-enterprise`):** `artery_wv2_prefers_reduced_motion` consulta `SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION)` (y flag CLI `--reduced-motion`) para suprimir movimiento espacial/escala/bucles `Drift` conservando *fades* y barra de carga visible (`A4`). Escala `0.97`/`0.985` solo al presionar (eliminada en *hover* en cards, fijadas, sello y dock per `B4`), compensación óptica `stroke-width="2.25"` en iconos `14–16px` (`app_icons.blood`), bordes oscuros translúcidos (`blanco 12%` / `38%`) y tests automáticos de contraste WCAG 2.2 AA (`≥ 4.5:1` texto/acento, `≥ 3.0:1` borde fuerte/foco) en los 3 temas.

- **ADR-15 (Blood `v0.0.30` y Auditoría Visual Nativa en 4 Capas 100% Headless — v0.8.2):**
  - **Actualización de toolchain a Blood `v0.0.30`:** adopta `motion.{Spring,Token}`, `ui.Size`, capacidad `.Random` para `bsqlite`, dependencias explícitas (`artery.components`, `ui.tokens`) y reemplazo de `ui.Metrics` por `w.slab.v.decl.len()`.
  - **Cero Python en auditoría (100% Blood + C23 aislado):** **Capa 1** (`caliper_tests.blood`, `chrome_caliper_tests.blood` sobre `pkg/ui/inspect`), **Capa 2** (`packages/tools/ui_audit/` → `dist/artery-audit.exe caliper`, 13 escenarios, `0` hallazgos, `< 800` nodos), **Capa 3** (`packages/adapters/win_audit_win/` `caps: []` + `png_canvas.blood` stdlib PNG/zlib/CRC32 → `artery-audit.exe run-all`) y **Capa 4** (Crítico Visual Ciego `W2` sin acceso al código).
  - **Headless real sin ventanas ni terminales:** `--headless`/`--smoke-test` lanzan con `CREATE_NO_WINDOW` + `SW_SHOWNOACTIVATE`, ventana `NonActivating` nacida oculta (`visible: false`), despojada de `WS_EX_TOPMOST` y aparcada en `(-8000, -8000)` (`artery_wv2_park_offscreen`), captura DX12 vía `PrintWindow`, web viva vía **CEF 158 windowless OSR** (`artery_cef_osr.c`, `Local\ArteryCefOsr_<pid>` seqlock con validación `ow <= 1920 && oh <= 1200` previa a multiplicar y rechazo `ERROR_ALREADY_EXISTS`), y `WM_ARTERY_CEF_OSR_WHEEL` (cero APIs de escritorio intrusivas).
  - **Rotación real en Windows DX12:** dado que `rotation_supported` permanece `false` en `pkg/ui` DX12, `reload_spinner_icon` (`packages/components/fx.blood`) dibuja el arco y flecha en GPU canvas (`0°..360°`) sin doble rotación.

## Hoja de Ruta v0.8.0

- **Split View:** división simultánea de dos pestañas activas dentro del viewport administrado por el pool WebView2.
- **Bloqueo básico de rastreadores:** filtrado de peticiones con `AddWebResourceRequestedFilter` en el adaptador WebView2.
- **PiP, Focus Reader y Descargas:** soporte de imagen en imagen, modo de lectura sin distracciones y gestión de descargas vía evento `DownloadStarting`.
- **Cuenta Google y sincronización Drive:** inicio de sesión OAuth 2.0 + OIDC + PKCE con loopback en el navegador del sistema y sincronización opcional en Drive (`appDataFolder` / `drive.file`) usando WinHTTP/Schannel, almacenamiento de credenciales con DPAPI y cifrado local AES-256-GCM (CNG).
- **Evaluación de persistencia y auth:** evaluar adaptadores remotos Turso/libSQL sobre `sql.Db` y compatibilidad/reuso con `baronunread/blood-oath`.

## Referencias

- [Visión General](../project_overview.md)
- [Sistema de Diseño](./design_system.md)
- [Changelog](../CHANGELOG.md)
