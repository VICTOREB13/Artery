---
title: Visión General del Proyecto — Artery
tipo: overview
estado: activo
fecha: 2026-12-25
tags: [overview, artery, blood, chromium, cef, desktop]
---

# Artery

Navegador de escritorio experimental para Windows x64 escrito en **Blood** (`v0.0.23`), estructurado bajo Monolito Modular, Vertical Slice Architecture (VSA), Micro-MVC y Arquitectura Hexagonal. Combina un **motor Chromium dual** (**CEF Minimal `158.0.7`** autocontenido o **WebView2** de respaldo) con una interfaz GPU nativa **Blood Press × Arc Pulse UX** renderizada directamente con **`pkg/ui`** (Direct3D 12 + DirectWrite + fuente **Allo**).

## Alcance

- **Capacidades activas (`v0.7.0`):**
  - Aplicación nativa `artery.exe` con icono propio PE `RT_ICON`/`RT_GROUP_ICON` (`16..256px`), instalador doble clic **Inno Setup 6** (`Artery-Setup-v0.7.0-win-x64.exe`) y paquete portátil `.zip` con `SHA256SUMS.txt`.
  - Interfaz GPU **Blood Press × Arc Pulse UX** en `packages/components` (`artery.components`, `caps: []`): obsidiana `#090909`, tinta cálida `#e3e1dd`, sellos carmesí `#ff2542`, 3 temas (`Editorial Dark`, `Editorial Light`, `Hemo Night`), sidebar vertical colapsable con 2 fijadas grandes (`Google` y `GitHub`), favicons SVG reales, `Novedades` filtrables por categoría, dock amplificador y micro-animaciones nativas (`v.spring`, `v.shared`, `ui.canvas.Drift`).
  - Motor Chromium dual tras `service WebEngine`: **CEF Minimal** (`external_message_pump` dirigido por eventos Win32, scroll fluido y restauración instantánea al cerrar pestañas) y **WebView2** de respaldo (`--engine cef|webview2|auto`).
  - Hibernación de pestañas en 2 fases (Fase 1 silencio/throttle → Fase 2 descarte duro a `0 MB`), bloqueador `O(log N)` de `3,571` rastreadores con caché `O(1)` por host, SQLite WAL puro (`pkg/bsqlite`), importador 1-clic de Chrome/Edge, Command Palette instantánea (`Ctrl+K`, `0 ms`) y actualizador GitHub Releases (`WinHTTP/Schannel` + CNG SHA-256).
- **Fuera de alcance por ahora (`v0.8.0+`):**
  - Autenticación OAuth/Google y sincronización opcional en Drive (evaluación de `blood-oath`).
  - Vista dividida (Split View), Picture-in-Picture y gestor de descargas integrado.
  - Gestor de contraseñas, extensiones y compilación propia de `chromium/chromium`.

## Índice

- [Arquitectura del Sistema](./architecture/architecture.md) — topología modular, fronteras hexagonales y ADRs.
- [Sistema de Diseño](./architecture/design_system.md) — tokens Blood Press × Arc Pulse, primitivas y fuente Allo.
- [Especificación de API](./architecture/api_spec.md) — plantilla base heredada del repositorio.
- [Changelog](./CHANGELOG.md) — trazabilidad histórica de cambios.
