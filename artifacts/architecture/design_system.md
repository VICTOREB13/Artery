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

### Superficies (escala oscura OKLCH / sRGB)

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

### Tipografía — Allo (SIL OFL 1.1)

- Archivos locales empaquetados en `assets/fonts/`: `AlloVariable.ttf` más estáticos `Allo-Regular.otf`, `Allo-Medium.otf`, `Allo-SemiBold.otf`, `Allo-Bold.otf` y `Allo-Oblique.otf`.
- Registro nativo en `pkg/ui` (DirectWrite) usando `blood_ui_font` en slots de usuario (`>= 16`):
  - Slot `16`: `Allo-Regular.otf` (cuerpo y Omnibox).
  - Slot `17`: `Allo-Medium.otf` (controles, botones y accesos rápidos).
  - Slot `18`: `Allo-Bold.otf` (marca `Artery` en la pantalla de inicio).
  - Slot `19`: `Allo-Oblique.otf` (énfasis editorial puntual).
- Intención de ejes variables (`AlloVariable.ttf`): `ROND 14–22` (precisión editorial con calidez sutil), `wght 400–700`, `opsz` ajustado por tamaño de texto.

### Espaciado y Geometría

- `topbar.height`: `52px` (lógicos, escalados por DPI).
- `sidebar.width`: `0px` en v0.1/v0.2 (reservado en `ChromeLayout.sidebar_w` para pestañas laterales estilo Zen en una versión futura).
- `omnibox.radius`: `10px`, altura `34px`, borde `1px` `#272a31` (en foco `#ff4057`).
- `control.size`: `32px x 32px`, radio `8px`, `gap` horizontal `6px`.
- `loadbar.height`: `2px` en el borde inferior de la barra superior (`#ff4057`).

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

### Interacción y Presupuesto

- Renderizado GPU nativo (`pkg/ui` con Direct3D 12 + DirectWrite), cero árboles DOM en la interfaz del navegador.
- Estados visuales claros: reposo, hover (`surface.overlay`), pressed (`surface.selected`), focus (`accent.pulse`), disabled (`ink.faint`).
- El viewport web (Chromium / WebView2) se oculta completamente en `StartPage` para que la UI GPU sea protagonista y se muestra estrictamente bajo `y = topbar.height` y `x = sidebar.width` en modo `Web`.
