---
title: Visión General del Proyecto — Artery
tipo: overview
estado: activo
fecha: 2026-12-25
tags: [overview, artery, blood, chromium, webview2, desktop]
---

# Artery

Navegador de escritorio minimalista para Windows escrito en **Blood**, estructurado bajo Monolito Modular, Vertical Slice Architecture (VSA), Micro-MVC y Arquitectura Hexagonal, usando **Chromium real (WebView2)** como motor web y **`pkg/ui`** nativo GPU como interfaz gráfica.

## Alcance

- **MVP (Fases 0–2):**
  - Aplicación nativa `artery.exe` para Windows x86-64.
  - Barra superior minimalista estilo Chrome tradicional renderizada en GPU (`pkg/ui` + Direct3D 12 + DirectWrite + fuente **Allo**).
  - Pantalla de inicio editorial **Artery** con buscador central y accesos rápidos.
  - Omnibox inteligente: resuelve URLs directas (`http://`, `https://`, dominios, `localhost`), `artery://newtab` y búsquedas en Google con percent-encoding UTF-8.
  - Navegación completa: `Atrás`, `Adelante`, `Recargar`, `Inicio`, sincronización de título/URL/carga e historial.
  - Motor Chromium real aislado tras el puerto hexagonal `WebEngine` mediante un adaptador FFI C23 mínimo para **Microsoft Edge WebView2**.
- **Fuera de alcance por ahora (fases futuras):**
  - Pestañas laterales estilo Zen (`ChromeLayout.sidebar_w` queda ya reservado).
  - Autenticación OAuth/Google (evaluación futura de `blood-oath`).
  - Gestor de contraseñas y extensiones.
  - Alternativa CEF o compilación directa de `chromium/chromium`.

## Índice

- [Arquitectura del Sistema](./architecture/architecture.md) — topología modular, fronteras hexagonales y ADRs.
- [Sistema de Diseño](./architecture/design_system.md) — paleta Artery Blood Editorial, fuente Allo y layout.
- [Especificación de API](./architecture/api_spec.md) — plantilla base heredada del repositorio.
- [Changelog](./CHANGELOG.md) — trazabilidad histórica de cambios.
