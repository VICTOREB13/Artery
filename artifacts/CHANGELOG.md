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

- Inicio del desarrollo de **Artery** (navegador Chromium en **Blood v0.0.23** con arquitectura Monolito Modular, VSA, Micro-MVC y Hexagonal).
- Sistema de diseño **Artery Blood Editorial** (`artifacts/architecture/design_system.md`) con paleta OKLCH oscura, acento carmesí `#ff4057` y fuente **Allo**.
- Instalación de skills `blood`, `blood-anything` y `stack-blood` en `.agents/skills/`.
- Preparación de paquetes `core`, `omnibox`, `navigation`, `chrome_ui` (`pkg/ui` GPU), adaptador FFI `webview2_win` (WebView2 SDK) y composition root `artery.app`.
- Incorporación previa de `artifacts/CHANGELOG.md` como Living Doc base obligatorio (PR #7), esqueletos `artifact-standards` (PR #8), `api_spec.md` particionable (PR #9), pulido Kaizen de scripts (PR #10) y `bun lint`/`bun fmt` nativos (PR #11).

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
