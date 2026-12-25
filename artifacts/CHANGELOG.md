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

- Pendiente de merge (PR de Issue #6, rama `feat/issue-6-app`, commit `5797043`): composition root `packages/app` (`artery.app`), parseo CLI (`--url`, `--smoke-test`), métricas físicas DPI (incluyendo franja de error `ERROR_STRIP_H`), carga de fuentes **Allo** y empaquetado local de `dist/artery.exe` + `dist/WebView2Loader.dll` + `dist/assets/fonts/` (no versionado en git).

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
