---
title: Sistema de Diseño — Artery
tipo: design_system
estado: activo
fecha: 2026-12-25
tags: [design_system, ui, artery, blood, allo, oklch]
---

# Sistema de Diseño — Artery

Estética **Artery Blood Editorial**: sobria, de alto contraste y precisión editorial, inspirada en `blood-lang.org`, los tokens OKLCH de `pkg/ui/tokens/theme.blood` y la referencia `FullBleed`. Se apoya en superficies oscuras escalonadas, bordes *hairline* de `1px`, acento carmesí medido y la fuente variable **Allo**.

## Tokens

### Temas de Artery

Artery expone tres temas identificados por `ThemeId` en `artery.core`: `EditorialDark` (predeterminado), `EditorialLight` y `HemoNight`.

#### Superficies y Bordes (sRGB)

| Token | Editorial Dark | Editorial Light | Hemo Night | Uso |
| :--- | :--- | :--- | :--- | :--- |
| `surface.sunken` | `#080b0f` | `#ffffff` | `#0c0917` | Fondo de la pantalla de inicio y pozo del Omnibox |
| `surface.base` | `#0f1216` | `#f4f7fb` | `#161127` | Barra superior, sidebar Zen y paneles estructurales |
| `surface.raised` | `#15191e` | `#ebeff4` | `#1f1936` | Botones secundarios, tarjetas y filas elevadas |
| `surface.overlay` | `#1d2126` | `#e2e7ed` | `#2a2247` | Hover de controles, menús flotantes y overlays GPU |
| `surface.selected` | `#232930` | `#d4dbe5` | `#362b58` | Estado activo, fila seleccionada o pulsada |
| `border.hairline` | `#272a31` | `#c7d0dc` | `#544061` | Separadores y contorno de `1px` en Omnibox y paneles |

#### Tintas y Acentos (sRGB)

| Token | Editorial Dark | Editorial Light | Hemo Night | Uso |
| :--- | :--- | :--- | :--- | :--- |
| `ink.text` | `#dee2e7` | `#1e2227` | `#fff3ec` | Texto principal, URLs activas y encabezados |
| `ink.quiet` | `#9a9fa6` | `#4e5359` | `#f1d5e3` | Placeholders, iconos en reposo y subtítulos |
| `ink.faint` | `#73787f` | `#73787f` | `#b8a0c2` | Iconos deshabilitados y metadatos secundarios |
| `accent.pulse` | `#ff4057` | `#c52b30` | `#ff8fb1` | Indicador activo ("Artery Pulse"), barra de carga y foco |
| `accent.blood` | `#e8605b` | `#b83b36` | `#ff93ae` | Acento editorial secundario y estados de énfasis |
| `state.ok` | `#7ccd8e` | `#206b38` | `#8ce0b3` | Conexión HTTPS y confirmaciones |
| `state.warn` | `#e0ae57` | `#7e4f04` | `#ffe6a3` | Advertencias no fatales |

### Superficies (escala oscura OKLCH — Editorial Dark)

| Token | Role | OKLCH | Hex sRGB | Uso |
| :--- | :--- | :--- | :--- | :--- |
| `surface.sunken` | Sunken | `0.148 0.010 255` | `#080b0f` | Fondo de la pantalla de inicio y pozo del Omnibox |
| `surface.base` | Base | `0.180 0.010 255` | `#0f1216` | Barra superior (Chrome UI) y paneles estructurales |
| `surface.raised` | Raised | `0.212 0.011 255` | `#15191e` | Botones secundarios, tarjetas de acceso rápido |
| `surface.overlay` | Overlay | `0.245 0.012 255` | `#1d2126` | Hover de controles y menús flotantes |
| `surface.selected` | Selected | `0.278 0.016 255` | `#232930` | Estado activo o pulsado |
| `border.hairline` | Hairline | — | `#272a31` | Separadores y contorno de `1px` en Omnibox y tarjetas |

### Tintas y Acentos

| Token | Hex sRGB | Uso |
| :--- | :--- | :--- |
| `ink.text` | `#dee2e7` | Texto principal, URLs activas y encabezados |
| `ink.quiet` | `#9a9fa6` | Placeholders, iconos en reposo y subtítulos |
| `ink.faint` | `#73787f` | Iconos deshabilitados (`Atrás`/`Adelante` sin historial) |
| `accent.pulse` | `#ff4057` | Indicador activo ("Artery Pulse"), barra de carga de `2px` y foco del Omnibox |
| `accent.blood` | `#e8605b` | Acento editorial secundario y estados de énfasis |
| `state.ok` | `#7ccd8e` | Conexión HTTPS / confirmación |
| `state.warn` | `#e0ae57` | Advertencias no fatales |

### Identidad Visual — Victor Engineer

| Token | Hex sRGB | Uso |
| :--- | :--- | :--- |
| `brand.red` | `#EF4444` | Isotipo y acento de marca Victor Engineer |
| `brand.obsidian` | `#131210` | Superficie oscura institucional para cabecera de marca |
| `brand.white` | `#FFFFFF` | Logotipo y texto de contraste sobre fondo oscuro o rojo |

- **Activos GPU `.argz` (`assets/brand/`):** cabecera mágica `"ARIG"` + `u32 LE` ancho + `u32 LE` alto + stream **GZip** con píxeles **RGBA8** (*straight-alpha*):
  - `ve-logo-dark.argz` (`295x84`, `7,980` bytes): logotipo horizontal para temas oscuros (`Editorial Dark` y `Hemo Night`, monograma `#EF4444` + texto `#FFFFFF`).
  - `ve-logo-light.argz` (`295x84`, `9,294` bytes): logotipo horizontal para tema claro (`Editorial Light`, monograma `#EF4444` + texto `#131210`).
  - `ve-isotipo-red.argz` (`64x40`, `1,779` bytes): isotipo compacto `#EF4444` para el pie de la pantalla de inicio en los 3 temas.
- **Activos vectoriales/PNG (`assets/brand/`):** `ve-logo-horizontal-dark-mode.svg`, `ve-logo-horizontal-light-mode.svg`, `ve-isotipo-red.svg` y `ve-isotipo-red.png`.

### Tipografía — Allo (SIL OFL 1.1)

- Archivos locales empaquetados en `assets/fonts/`: `AlloVariable.ttf` más estáticos `Allo-Regular.otf`, `Allo-Medium.otf`, `Allo-SemiBold.otf`, `Allo-Bold.otf` y `Allo-Oblique.otf`.
- Registro nativo en `pkg/ui` (DirectWrite) usando `blood_ui_font` en slots de usuario (`>= 16`):
  - Slot `16`: `Allo-Regular.otf` (cuerpo y Omnibox).
  - Slot `17`: `Allo-Medium.otf` (controles, botones y accesos rápidos).
  - Slot `18`: `Allo-Bold.otf` (marca `Artery` en la pantalla de inicio).
  - Slot `19`: `Allo-Oblique.otf` (énfasis editorial puntual).
- Intención de ejes variables (`AlloVariable.ttf`): `ROND 14–22` (precisión editorial con calidez sutil), `wght 400–700`, `opsz` ajustado por tamaño de texto.

### Espaciado y Geometría

- `topbar.height`: `52px` en modo normal (lógicos, escalados por DPI).
- `topbar.compact_trigger`: `6px` en modo **Compact Auto-Hide** (franja superior sensible que revela la barra al pasar el cursor o enfocar el Omnibox).
- `sidebar.width`: `0px` colapsada o `240px` desplegada en **Zen vertical sidebar** (`ChromeLayout.sidebar_w`).
- `command_palette.width`: `560px` centrado, con un máximo de `8` filas visibles simultáneamente y scroll interno.
- `omnibox.radius`: `10px`, altura `34px`, borde `1px` `border.hairline` (en foco `accent.pulse`).
- `control.size`: `32px x 32px`, radio `8px`, `gap` horizontal `6px`.
- `loadbar.height`: `2px` en el borde inferior de la barra superior (`accent.pulse`).

## Componentes

### Barra Superior (Chrome tradicional minimalista)

- Controles a la izquierda: `Atrás` (`<`), `Adelante` (`>`), `Recargar` (`↻`), `Inicio` (`⌂`).
- Centro expansible: campo **Omnibox** con prefijo visual de punto rojo **Artery Pulse** (indica estado de carga/activo) y envío directo con `Enter`.
- Microcopy directo y libre de relleno: placeholder `"Buscar o escribir URL"`, error de una sola frase sin jerga.

### Pantalla de Inicio (StartPage)

- Fondo sólido `surface.sunken` (`#080b0f`).
- Encabezado editorial `"Artery."` (marca en `Allo-Bold`, punto en `accent.pulse`).
- Buscador central limpio (`max-width: 580px`, altura `46px`, radio `12px`, `Enter` lanza búsqueda en Google o navegación directa).
- Fila compacta de 3 accesos rápidos (`Google`, `GitHub`, `Blood Lang`).

### Sidebar Vertical Zen

- Ancho fijo de `240px` sobre `surface.base` con separador derecho `1px` `border.hairline`.
- Agrupa pestañas fijadas, pestañas activas del espacio de trabajo y selector de workspace.
- Cuando se activa el modo **Compact Auto-Hide**, el chrome superior se repliega a una franja de disparo de `6px` (`ChromeLayout { top_bar_h: 6.0, sidebar_w: 240.0 }`) maximizando el área útil de lectura.

### Command Palette y Overlays GPU

- La **Command Palette** mide `560px` de ancho, se centra horizontalmente y muestra hasta `8` filas visibles (comandos, pestañas abiertas, marcadores e historial reciente).
- Todos los overlays GPU (Command Palette, historial, marcadores, ajustes e importador) se dibujan íntegramente en `pkg/ui` sobre `surface.overlay` con borde `1px` `border.hairline`.
- Por el invariante Z-order (`mode is .Web && overlay is .None`), cualquier overlay visible oculta el HWND de WebView2 para evitar solapamientos nativos y garantizar interacción limpia con teclado y ratón.

### Ajustes / Acerca de y Novedades (Changelog)

- **Ajustes / Acerca de (`overlay`):** encabezado con `ve-logo-dark.argz` o `ve-logo-light.argz` (`295x84`, según el tema activo) sobre `surface.raised`, versión instalada (`v0.3.1`), atribución a **Victor Engineer**, enlace al repositorio y control de estado del auto-updater (`Buscar`, `Actualizar`, mensaje claro en una sola frase en caso de error).
- **Novedades (Changelog):** lista vertical con scroll interno alimentada por `artery.releases.parse_changelog_md` sobre `assets/CHANGELOG.md`, agrupando cada release (`## [X.Y.Z] - YYYY-MM-DD`) en secciones directas (`Added`, `Changed`, `Fixed`, `Verified`) sin decoración superflua.

### Interacción y Presupuesto

- Renderizado GPU nativo (`pkg/ui` con Direct3D 12 + DirectWrite), cero árboles DOM en la interfaz del navegador.
- Estados visuales claros: reposo, hover (`surface.overlay`), pressed (`surface.selected`), focus (`accent.pulse`), disabled (`ink.faint`).
- El viewport web (Chromium / WebView2) se oculta completamente en `StartPage` y cuando existe un overlay GPU activo, y se muestra estrictamente bajo `y = topbar.height` y `x = sidebar.width` en modo `Web` sin overlay.
