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
  App["packages/app (Composition Root)"] --> UI["packages/features/chrome_ui (pkg/ui GPU + Allo)"]
  App --> Nav["packages/features/navigation (caps: [])"]
  App --> WV2["packages/adapters/webview2_win (FFI C23 + COM)"]
  Nav --> Omni["packages/features/omnibox (caps: [])"]
  Nav --> Core["packages/core (Puertos WebEngine / BrowserChrome)"]
  Omni --> Core
  UI --> Nav
  UI --> Core
  WV2 --> Core
  WV2 --> Chromium["Edge WebView2 Runtime (Chromium)"]
```

## Fronteras y ADRs

| Paquete | Capacidades | Responsabilidad | Contrato de Frontera |
| :--- | :--- | :--- | :--- |
| `packages/core` | `caps: []` | Puertos hexagonales y geometría de layout | `service WebEngine`, `service BrowserChrome`, `ChromeLayout`, `NavError`, `EngineEvent` |
| `packages/features/omnibox` | `caps: []` | Clasificación URL vs búsqueda y encoding UTF-8 | `resolve_input(raw, provider) -> OmniboxTarget` |
| `packages/features/navigation` | `caps: []` | Máquina de estados de navegación | `handle_msg(mut state, move msg) needs { WebEngine, BrowserChrome }` |
| `packages/features/chrome_ui` | `caps: []` (`ui` con `allow_ffi: true`) | Barra superior, pantalla de inicio y tema editorial | `draw_chrome(state, mut view)` con tokens de diseño y fuente **Allo** |
| `packages/adapters/webview2_win` | `caps: []`, `ffi` (`artery_wv2_*`) | Único puente C23 + COM hacia WebView2 | `layer WebEngine.WebView2` con cola FIFO `SRWLOCK` |
| `packages/app` | `caps: [.Env, .Fs, .Stdio]` (`allow_ffi: true` en deps) | Composition root, bucle principal y empaquetado | `artery.exe` + `WebView2Loader.dll` + `assets/fonts/` |

- **ADR-01 (Motor Chromium vía WebView2):** Se reutiliza Microsoft Edge WebView2 Runtime (`Chromium`) detrás de `service WebEngine` para obtener navegación web real, TLS auditado y JavaScript moderno sin compilar 100 GB de `chromium/chromium`. Cambiar a CEF en el futuro solo requiere un nuevo adaptador.
- **ADR-02 (UI nativa GPU en Blood `pkg/ui`):** La barra superior y la pantalla de inicio usan `pkg/ui` (Direct3D 12 + DirectWrite) para mantener la mayor superficie posible en Blood nativo, con ventana hija Win32 `WS_CHILD | WS_CLIPSIBLINGS` para WebView2 bajo `top_bar_h`.
- **ADR-03 (Reserva para pestañas laterales estilo Zen):** `ChromeLayout` incluye `sidebar_w: f32` (inicialmente `0.0`) para incorporar pestañas verticales en fases posteriores sin romper `viewport_for` ni los adaptadores.
- **ADR-04 (Living Docs orgánicos y deltas en GitHub):** `artifacts/` conserva únicamente documentación viva; tareas, PRs, Walk en vivo y releases se gestionan en GitHub.
- **ADR-05 (Política dinámica de versiones):** Los SDKs externos (WebView2, LLVM, Blood) se verifican siempre contra la última versión estable vigente antes de instalarlos o actualizarlos.

## Referencias

- [Visión General](../project_overview.md)
- [Sistema de Diseño](./design_system.md)
- [Changelog](../CHANGELOG.md)
