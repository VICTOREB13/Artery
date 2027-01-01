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
| `border.hairline` | `rgba(255,255,255,0.12)` | `#c5c0b6` | `rgba(255,255,255,0.14)` | Contorno sutil de `1px` en reposo |
| `border.strong` | `rgba(255,255,255,0.38)` | `#7c766b` | `rgba(255,255,255,0.40)` | Contorno enfocado/activo (`≥ 3.0:1`) |
| `focus.ring` | `#ff2542` | `#c81830` | `#ff5484` | Anillo de foco por teclado (`≥ 3.0:1`) |

#### Tintas y Acentos (sRGB)

| Token | Editorial Dark | Editorial Light | Hemo Night | Uso |
| :--- | :--- | :--- | :--- | :--- |
| `ink.text` | `#e3e1dd` | `#171614` | `#f7eef4` | Texto principal y encabezados |
| `ink.quiet` | `#9b9891` | `#4b4943` | `#d6bdd0` | Placeholders, subtítulos e iconos (`≥ 4.5:1`) |
| `ink.faint` | `#8a8780` | `#5c5850` | `#a78cb2` | Índices, keycaps y metadatos (`≥ 4.5:1`) |
| `accent.pulse` | `#ff2542` | `#c81830` | `#ff5484` | Sellos activos, barra de carga y foco |
| `accent.blood` | `#ff4057` | `#a61327` | `#ff7ba0` | Estado hover/pressed del acento |
| `accent.soft` | `pulse` 16% | `pulse` 12% | `pulse` 20% | Relleno suave de estados activos |
| `state.ok` | `#6bd18a` | `#1e6e39` | `#7be0b0` | HTTPS y categoría `VELOCIDAD` |
| `state.warn` | `#e0ae57` | `#7e4f04` | `#ffe6a3` | Advertencias no fatales |

### Primitivas en 3 Capas y Física (`packages/components/`)

Paquete puro *Extract-Ready* `artery.components` (`caps: []`, cero símbolos de navegador, genérico `<Msg>`):

- **Capa 1 (`headless.blood`):** `MotionPolicy` (`reduced_motion`, `tempo` `[0.5, 2.0]`), `ClosingState` (desmontaje diferido, no enfocable al cerrar), `RovingFocus` (LTR/RTL), `SelectionState` (`ChangeReason`) y `HoldConfirm` (`900ms` para acciones destructivas).
- **Tokens, radios `R` y WCAG (`tokens.blood`, `contrast.blood`):** `DesignTheme` (`dark`, `light`, `hemo`), `RadiusScale.from_base(R)` (`0.6R..2.6R`) + `RadiusScale.editorial()`, bordes oscuros translúcidos, `focus_ring` y tests automáticos WCAG 2.2 AA (`≥ 4.5:1` texto/acento, `≥ 3.0:1` bordes fuertes/foco).
- **Motion Tokens (`motion.blood`):** `SCALE_PRESS` (`0.97`), `SCALE_CHOICE` (`0.985`) solo al presionar (prohibida la escala en *hover* per `B4`), tokens por frecuencia (`SPRING_PRESS`, `SPRING_POP`, `SPRING_SELECTION`, `SPRING_HIGHLIGHT`, `SPRING_DIALOG`, `SPRING_TOAST`, `SPRING_THUMB`, `SPRING_SIDEBAR`, `SPRING_DISMISS`), y `SPRING_BOUNCE_S` reservado a micro-acentos.
- **Efectos y controles (`fx.blood`, `badge.blood`, `button.blood`, `controls.blood`, `surface.blood`, `media.blood`):** `pulse_dot`, `loading_beam` (permanece visible en tono suave bajo `reduced_motion`), `star_burst_fx`, `toast_banner` (fade en sitio bajo `reduced_motion`), `overlay_card`, `sliding_segment_item`, `toggle_row`, `media_or_monogram` y `optical_stroke_width(size_pt)` (`2.25` en `≤16px`, `2.0` en `≤24px`, `1.5` en `>24px`).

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

## Auditoría Caliper y Visual (4 Capas — v0.8.2)

- **Caliper estricto (`pkg/ui/inspect` + `artery-audit.exe caliper`):** verifica los 13 escenarios principales con `0` hallazgos de layout, contraste WCAG 2.2 AA (`>= 4.5:1` texto, `>= 3.0:1` bordes fuertes/foco), invariancia de layout en *hover*/activo/toast y presupuesto `< 800` nodos (`max_nodes = 245`).
- **Iconos animados en GPU canvas:** `reload_spinner_icon` (`packages/components/fx.blood`) rota en GPU canvas (`0°..360°`) para garantizar giro real en Windows DX12 sin depender de `rotation_supported`.
- **Capturas y filmstrips headless (`artery-audit.exe run-all`):** matriz HiDPI de 7 vistas, 7 macro-recortes `4× NN` (incluyendo `crop_focus_ring.png` y `crop_settings_cards.png`), 3 filmstrips (`star`, `nav-reload`, `theme-toast`, `f0` pre-disparo) y `scroll_bench.json` fail-closed sobre CEF 158 windowless OSR sin ventanas ni terminales.
- **Revisión ciega (`W2-blind-critic`):** cada iteración visual importante pasa una revisión independiente de PNGs y JSONs sin acceso al código fuente.
