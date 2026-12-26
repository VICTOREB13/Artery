---
title: Sistema de Diseño — Artery
tipo: design_system
estado: activo
fecha: 2026-12-25
tags: [design_system, ui, artery, blood, allo, blood-press]
---

# Sistema de Diseño — Artery

Estética **Blood Press × Arc Pulse UX (v0.7.0)**: lenguaje visual editorial de alto contraste construido sobre el motor GPU nativo de Blood (`pkg/ui` con Direct3D 12 + DirectWrite). Une la paleta plana obsidiana de **Blood Press** (líneas de `1px`, esquinas precisas de `2px`, sellos carmesí y cero halos difusos) con la fluidez táctil de **Arc Pulse** (resortes `v.spring`, geometría compartida `v.shared` y efectos continuos `ui.canvas.Drift`).

## Tokens

### Temas Editoriales (3 variantes)

Artery expone tres temas identificados por `ThemeId` en `artery.core`: `EditorialDark` (predeterminado), `EditorialLight` y `HemoNight`, reflejados en `artery.components.ArteryTheme`.

#### Superficies y Bordes (sRGB)

| Token | Editorial Dark | Editorial Light | Hemo Night | Uso |
| :--- | :--- | :--- | :--- | :--- |
| `surface.sunken` | `#090909` | `#f4f1ea` | `#0b0714` | Fondo StartPage y pozos hundidos |
| `surface.base` | `#0f0f0f` | `#ffffff` | `#120b20` | Barra superior, sidebar y paneles |
| `surface.raised` | `#151515` | `#ebe7de` | `#1a122e` | Tarjetas rápidas, fijadas y botones secundarios |
| `surface.overlay` | `#1d1d1d` | `#e0dbd0` | `#24193f` | Hover, keycaps y overlays GPU |
| `surface.selected` | `#242424` | `#d4cec2` | `#302252` | Pestaña activa o control pulsado |
| `border.hairline` | `#242424` | `#cbc4b6` | `#3c2b54` | Contorno de `1px` en reposo |
| `border.strong` | `#383838` | `#a89f8e` | `#5a4278` | Contorno enfocado o activo |

#### Tintas y Acentos (sRGB)

| Token | Editorial Dark | Editorial Light | Hemo Night | Uso |
| :--- | :--- | :--- | :--- | :--- |
| `ink.text` | `#e3e1dd` | `#171614` | `#f7eef4` | Texto principal y encabezados |
| `ink.quiet` | `#9c9994` | `#4d4a44` | `#c8b4cf` | Placeholders, subtítulos e iconos en reposo |
| `ink.faint` | `#6c6964` | `#6e6960` | `#8f7aa0` | Índices, keycaps y metadatos |
| `accent.pulse` | `#ff2542` | `#c81e36` | `#ff4f8b` | Sellos activos, barra de carga y foco |
| `accent.blood` | `#d91b35` | `#a3172b` | `#e03373` | Estado hover/pressed del acento |
| `accent.soft` | `pulse` 16% | `pulse` 12% | `pulse` 20% | Relleno suave de estados activos |
| `state.ok` | `#6bd18a` | `#1e6e39` | `#7be0b0` | HTTPS y categoría `VELOCIDAD` |
| `state.warn` | `#e0ae57` | `#7e4f04` | `#ffe6a3` | Advertencias no fatales |

### Primitivas y Física (`packages/components/`)

Paquete puro `artery.components` (`caps: []`, genérico `<Msg>`):

- **Motion Tokens (`motion.blood`):**
  - `SPRING_SNAP`: cambios instantáneos y micro-revelados (hover `×`).
  - `SPRING_PILL` / `TOKEN_PILL`: deslizamiento de píldoras e indicador de pestaña activa (`v.shared`).
  - `SPRING_SIDEBAR` / `TOKEN_SIDEBAR`: expansión/contracción del sidebar (`240px`).
  - `SPRING_BOUNCE_S` (`bounce: 0.48`) / `TOKEN_BOUNCE`: rebote táctil en tarjetas de tema, `Eco | Balanceado`, fijadas, estrella y sello inclinable.
  - **Regla Raycast (`Ctrl+K`):** la **Command Palette** abre con `.Snap` (`0 ms`).
- **Efectos continuos (`fx.blood`):**
  - `pulse_dot`: punto vivo con `ui.canvas.Drift.Breathe`.
  - `loading_beam`: haz deslizante continuo `2px` (`ui.canvas.Drift.Slide`).
  - `star_burst_fx`: anillo expansivo y 6 chispas radiales al marcar favoritos.
  - `toast_banner`: aviso flotante no bloqueante (`overlay: true, blocks_input: false`).
- **Controles (`badge.blood`, `button.blood`, `controls.blood`, `surface.blood`, `media.blood`):**
  - `stamp_badge` (`[ACTIVO]`, `CHROMIUM · BLOOD`, categorías de `Novedades`).
  - `sliding_segment_item` (`ws_plate`, `perf_plate`, `cl_filter_plate`).
  - `toggle_row` sobre `ui.kit.switch_sized` con transición de opacidad y resorte de perilla.
  - `overlay_card` plano con `1px` hairline, `fade_exit` y `enter_dy: 10.0`.
  - `favicon_or_monogram` y `icon_or_glyph` con fallback tipográfico limpio.

### Iconos, Favicons y Marca

- **20 iconos Lucide-style** (`assets/icons/*.svg`) rasterizados a `32×32` (2× HiDPI) en `packages/app/app_icons.blood`.
- **Favicons SVG reales** (`assets/favicons/*.svg`): `google`, `github` (variante clara y oscura `#111111` para `Editorial Light`), `blood-lang` y `globe`.
- **Identidad Artery y Victor Engineer** (`assets/brand/`): `artery.ico` (7 tamaños `16..256px`), `artery-icon.svg`, `ve-logo-dark.argz`, `ve-logo-light.argz` y `ve-isotipo-red.argz`.

### Tipografía — Allo (SIL OFL 1.1)

- Slots DirectWrite reservados (`>= 16`): `16` `Allo-Regular.otf`, `17` `Allo-Medium.otf`, `18` `Allo-Bold.otf`, `19` `Allo-Oblique.otf`.

### Espaciado y Geometría

- `TOP_BAR_H`: `52px`, `LOAD_BAR_H`: `2px`.
- `SIDEBAR_W`: `240px`, `VIEWPORT_INSET`: `0px` (marco limpio Blood Press sin margen muerto).
- `CONTROL_RADIUS`: `2px`, `HAIRLINE_H`: `1px`.
- `TAB_ROW_H`: `34px`, indicador `3px` carmesí con índice `01`/`02` y título truncado UTF-8 seguro a 1 línea (`18` bytes + `…`).
- `START_SEARCH_MAX_W`: `600px`, `START_SEARCH_H`: `50px`, botón carmesí `IR` centrado (`44×30`).

## Componentes

- **Barra Superior (`chrome_topbar_v3.blood`):** toggle de sidebar visible **solo** cuando el sidebar está colapsado (`v.shared("sidebar_toggle_morph")`), `back`, `forward`, `reload` (giro `360°`), `home` (rebote), omnibox con `pulse_dot` / escudo HTTPS y keycap `Ctrl+K`, estrella con `star_burst_fx` y `loading_beam`.
- **Sidebar (`chrome_sidebar_view.blood` + `chrome_sidebar_dock.blood`):** cabecera `ARTERY` con isotipo + `pulse_dot` + toggle colapsable, selector deslizante `Personal | Trabajo`, botón `+ NUEVA PESTAÑA`, **2 fijadas grandes** (`Google` y `GitHub`, `72px` alto, favicon `26×26`), lista de pestañas con `01`/`02` y `×` al hover, dock amplificador (`1.24×` / `1.10×`) de 1 fila y píldora de tema.
- **StartPage (`chrome_startpage_view.blood`):** isotipo `40×40` + marca `Artery.` (`54pt`), sello inclinable `CHROMIUM · BLOOD`, subtítulo `"Web nativa. Cero lastre."`, buscador con botón `IR` centrado, 3 tarjetas rápidas con favicons SVG y píldora `VE · Artery v0.7.0`.
- **Ajustes y Novedades (`chrome_settings_view.blood` + `chrome_changelog_view.blood`):** tarjetas de tema con `[ACTIVO]` deslizante, switches animados, `Eco | Balanceado` deslizante, estado dinámico del motor y reglas de bloqueo desde el arranque, actualizaciones GitHub y cronología `Novedades` filtrable (`Todas | Velocidad | Diseño | Estabilidad`).
- **Toast Flotante (`chrome_shell_view.blood`):** capa `overlay: true, blocks_input: false` en esquina inferior derecha que no altera la raíz `"chrome"`.
