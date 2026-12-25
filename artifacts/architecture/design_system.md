---
title: Sistema de Diseño — Artery
tipo: design_system
estado: activo
fecha: 2026-12-25
tags: [design_system, ui, artery, blood, allo, arc-zen]
---

# Sistema de Diseño — Artery

Estética **Artery Arc / Zen (v0.6.0)**: lenguaje visual atmosférico y táctil construido directamente sobre el motor GPU nativo de Blood (`pkg/ui` con Direct3D 12 + DirectWrite). Combina curvas **Squircle** continuas, gradientes de fondo sutiles, bordes ópticos `ui.GlassRim`, sombras GPU reales, iconografía vectorial uniforme y tipografía **Allo**.

## Tokens

### Temas Atmosféricos (3 variantes)

Artery expone tres temas identificados por `ThemeId` en `artery.core`: `EditorialDark` (predeterminado), `EditorialLight` y `HemoNight`.

#### Superficies, Gradientes y Profundidad (sRGB)

| Token | Editorial Dark | Editorial Light | Hemo Night | Uso |
| :--- | :--- | :--- | :--- | :--- |
| `surface.sunken` | `#080b0f` | `#ffffff` | `#0c0917` | Pozo del Omnibox y dock de iconos |
| `surface.base` | `#0f1216` | `#f4f7fb` | `#161127` | Barra superior, sidebar Zen y controles |
| `surface.raised` | `#15191e` | `#ebeff4` | `#1f1936` | Tarjetas rápidas, segmentos activos y botones |
| `surface.overlay` | `#1d2126` | `#e2e7ed` | `#2a2247` | Hover, keycaps y overlays flotantes GPU |
| `surface.selected` | `#232930` | `#d4dbe5` | `#362b58` | Estado activo o pulsado |
| `surface.shell` | `#0b0d12` | `#e8edf4` | `#110c20` | Marco perimetral (`VIEWPORT_INSET`) |
| `surface.grad_top` | `#1a131a` | `#fdf8f9` | `#2c1637` | Tope del gradiente atmosférico StartPage/overlays |
| `surface.grad_bot` | `#080b0f` | `#f0f4f9` | `#0c0917` | Base del gradiente atmosférico |
| `border.hairline` | `#272a31` | `#c7d0dc` | `#544061` | Separadores de `1px` y contorno en reposo |
| `rim.glow` | `#ffd6dc` (14%) | `#ffffff` (72%) | `#ffc6d9` (20%) | Borde especular en tarjetas elevadas |
| `shadow.alpha` | `0.36` | `0.14` | `0.44` | Opacidad base de sombras GPU |

#### Tintas y Acentos (sRGB)

| Token | Editorial Dark | Editorial Light | Hemo Night | Uso |
| :--- | :--- | :--- | :--- | :--- |
| `ink.text` | `#dee2e7` | `#1e2227` | `#fff3ec` | Texto principal, URLs activas y encabezados |
| `ink.quiet` | `#9a9fa6` | `#4e5359` | `#f1d5e3` | Placeholders, iconos en reposo y subtítulos |
| `ink.faint` | `#73787f` | `#6b7179` | `#b8a0c2` | Iconos deshabilitados, keycaps y metadatos |
| `accent.pulse` | `#ff4057` | `#c52b30` | `#ff8fb1` | Indicador activo, barra de carga y foco |
| `accent.blood` | `#e8605b` | `#b83b36` | `#ff93ae` | Acento editorial secundario |
| `accent.soft` | `pulse` 16% | `pulse` 12% | `pulse` 20% | Relleno suave en mosaicos y botones activos |
| `state.ok` | `#7ccd8e` | `#206b38` | `#8ce0b3` | Escudo HTTPS y confirmaciones |
| `state.warn` | `#e0ae57` | `#7e4f04` | `#ffe6a3` | Advertencias no fatales |

Nota: en `EditorialDark`, `ink.faint` mantiene `#73787f` para compatibilidad contractual con los tests v0.2.0; en `EditorialLight` se oscurece a `#6b7179` para sostener contraste legible.

### Primitivas GPU Arc / Zen (`chrome_primitives.blood`)

- **Motion Tokens (`emil-design-eng`):**
  - `SPRING_PANEL = ui.motion.Spring { duration: 0.22, bounce: 0.08 }` para overlays ocasionales (Ajustes, Historial, Marcadores, Importador, Novedades, Sugerencias).
  - `SPRING_CONTROL = ui.motion.Spring { duration: 0.15, bounce: 0.0 }` para controles, segmentos y toggles.
  - **Regla Raycast (`Ctrl+K`):** la **Command Palette** usa `zen_overlay_card(true, ...)` -> `transition: .Snap` (`0 ms`, `fade_enter: false`, `enter_dy: 0.0`).
- **Primitivas:**
  - `zen_icon_btn`: botón `Squircle` (`9px`), hover/pressed surface, `pressed_opacity: 0.82`, indicador opcional de actualización (`dot`).
  - `zen_segmented_chip` + `zen_segment_track`: control segmentado sobre pista hundida; el segmento activo se eleva con `shadow_blur: 8.0`, `shadow_dy: 2.0`, `shadow_alpha: 0.22` y `ui.GlassRim`.
  - `zen_overlay_card(instant)`: tarjeta `Squircle` (`16px`) con `ui.Gradient` vertical, `ui.GlassRim`, `shadow_blur: 28.0`, `shadow_dy: 12.0` y `shadow_alpha` por tema.
  - `zen_toggle_row`: fila de preferencia horizontal con etiqueta + descripción corta e interruptor cápsula nativo (pista + perilla circular con sombra).
  - `zen_kbd_chip`: píldora de atajo (`Ctrl+K`, `Ctrl+T`, `Esc`).

### Iconos Vectoriales (`assets/icons/` + `chrome_icons.blood`)

- 20 iconos Lucide-style (`viewBox="0 0 24 24"`, `stroke-width="1.75"`, `< 500 bytes` c/u): `sidebar`, `arrow-left`, `arrow-right`, `rotate-cw`, `home`, `star`, `star-fill`, `plus`, `x`, `search`, `command`, `bookmark`, `history`, `download`, `sparkles`, `settings`, `palette`, `shield`, `moon`, `panel-top`.
- `artery.chrome_ui` permanece puro (`caps: []`, sin acceso a disco). `ChromeIcons` expone slots `ui.ImageId` inicializados en `.none()` para que `packages/app` rasterice cada SVG vía `pkg/svg` (`svg.render`) y los suba con `lw.sh.upload_image(...)`.
- Si un slot está en `.none()`, `draw_icon_or_glyph` dibuja un glifo compacto con contraste garantizado en los 3 temas.

### Identidad Visual — Victor Engineer

- Activos GPU `.argz` en `assets/brand/`: `ve-logo-dark.argz`, `ve-logo-light.argz` y `ve-isotipo-red.argz`.
- Colores de marca: `brand.red` (`#EF4444`), `brand.obsidian` (`#131210`), `brand.white` (`#FFFFFF`).

### Tipografía — Allo (SIL OFL 1.1)

- Slots DirectWrite reservados (`>= 16`):
  - `16`: `Allo-Regular.otf` (cuerpo, Omnibox, descripciones).
  - `17`: `Allo-Medium.otf` (controles, botones, pestañas).
  - `18`: `Allo-Bold.otf` (marca `Artery.` en `52pt` y encabezados).
  - `19`: `Allo-Oblique.otf` (énfasis puntual).

### Espaciado y Geometría

- `TOP_BAR_H`: `52px` (`LOAD_BAR_H`: `2px`).
- `SIDEBAR_W`: `240px`.
- `VIEWPORT_INSET`: `6px` (marco `Squircle` de radio `SHELL_RADIUS: 12px` alrededor del área de contenido en modo normal).
- `COMPACT_STRIP_H`: `6px` en modo **Compact Auto-Hide** web (sin inset cuando está activo).
- `OMNIBOX_V3_H`: `36px`, `OMNIBOX_V3_RADIUS`: `11px` (`Squircle`).
- `START_SEARCH_MAX_W`: `600px`, `START_SEARCH_H`: `50px`, `START_SEARCH_RADIUS`: `14px`.
- `TAB_ROW_H`: `34px`, indicador carmesí `3px × 14px` cápsula.
- `PALETTE_MAX_W`: `560px`, `PALETTE_MAX_ROWS`: `8`.
- `OVERLAY_PANEL_W`: `620px`, `OVERLAY_RADIUS`: `16px`.

## Componentes

### Barra Superior Arc / Zen (`chrome_topbar_v3.blood`)

- Cluster limpio de iconos a la izquierda: `sidebar`, `back`, `forward`, `reload`, `home`.
- **Omnibox Squircle elevado** (`36px`) con indicador escudo HTTPS o punto **Artery Pulse**, campo editable y chip clicable `Ctrl+K`.
- Estrella de marcador a la derecha (se eliminaron los botones redundantes `"Ir"` y `"Min"`).

### Sidebar Vertical Zen (`chrome_sidebar_view.blood` + `chrome_sidebar_dock.blood`)

- Control segmentado superior para espacios (`Personal` | `Trabajo`).
- Botón `+ Nueva pestaña` en `Squircle` con keycap `Ctrl+T`.
- Sección **FIJADAS** en cuadrícula de **2 columnas** con mosaicos `Squircle`.
- Pestañas regulares (`34px`) con cápsula carmesí `3px × 14px`, icono de luna en hibernación y botón cerrar discreto.
- **Dock inferior de una sola fila** (6 iconos: Marcadores, Historial, Importar, Compacto, Novedades, Ajustes + punto carmesí de actualización) y píldora de tema debajo.

### Pantalla de Inicio y Shell (`chrome_startpage_view.blood` + `chrome_shell_view.blood`)

- Gradiente atmosférico vertical por tema, marca `Artery.` (`52pt`), buscador flotante `Squircle` con sombra profunda (`shadow_blur: 28`, `shadow_dy: 10`), 3 tarjetas rápidas (`Google`, `GitHub`, `Blood Lang`) con insignias de color y píldora inferior `VE` que abre Ajustes.

### Ajustes y Overlays (`chrome_settings_view.blood`, `chrome_overlays_view.blood`, `chrome_panels_view.blood`, `chrome_changelog_view.blood`)

- **Ajustes:** tarjetas visuales de los 3 temas con muestras de color, interruptores cápsula para `Barra lateral`, `Modo compacto`, `Rastreadores` y `Pausar en <host>`, control segmentado `Eco | Balanceado`, tarjeta Victor Engineer (subtítulo dinámico CEF minimal vs WebView2) y tarjeta de actualizaciones GitHub.
- **Command Palette (`Ctrl+K`):** apertura instantánea (`.Snap`, `0 ms`), icono de comando, keycap `Esc`, máx. `8` filas.
- **Sugerencias, Historial, Marcadores, Importador y Novedades:** `zen_overlay_card(false)` con `SPRING_PANEL`.

### Presupuesto y Renderizado

- Renderizado GPU nativo (`pkg/ui`), cero DOM en la UI del navegador.
- Invariante Z-order: el viewport web se oculta en `StartPage` y con cualquier overlay abierto; cuando `mode is .Web && overlay is .None`, `packages/app` alinea los límites del HWND hijo respetando `VIEWPORT_INSET` (y `0px` en modo compacto).
