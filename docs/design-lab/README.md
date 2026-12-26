# Artery Design Lab (Issue #62)

Tres prototipos HTML/CSS/JS **100 % autocontenidos** (cero dependencias CDN, SVGs inline reales) para elegir la dirección visual y de movimiento de **Artery v0.7** antes de portar los cambios a Blood GPU (`pkg/ui`).

## Cómo abrirlos

Abre `docs/design-lab/index.html` directamente en tu navegador (funciona offline por `file://` o mediante servidor local). Desde ahí puedes alternar entre los 3 prototipos, probar el tamaño Desktop vs `820px`, marcar el checklist interactivo y abrir cualquiera a pantalla completa.

## Las 3 direcciones

| Archivo | Nombre | Enfoque |
| --- | --- | --- |
| `01-blood-press.html` | **Blood Press** | Obsidiana pura `#090909`, tinta cálida `#e3e1dd`, líneas de `1px`, esquinas `0–2px`, sellos carmesí tipo `blood-lang.org` y `Novedades` en formato pliego editorial. |
| `02-arc-pulse.html` | **Arc Pulse** | Shell atmosférico con viewport flotante (`8px` inset + borde especular), cápsulas deslizantes en espacios y pestañas, mosaicos `2×2` y mini-dock inferior con efecto lupa. |
| `03-artery-kinetic.html` | **Artery Kinetic ★** | Recomendada: pureza obsidiana y sellos carmesí de Blood (`"Web nativa. Cero lastre."` / `"Motor Chromium · UI en Blood."`) combinados con cápsulas deslizantes y fluidez tipo Arc/Zen. |

## Archivos compartidos

- `shared.css`: tokens de los 3 temas (`Editorial Dark`, `Editorial Light`, `Hemo Night`), curvas físicas `linear()` con fallback `ease-out`, `@starting-style` + `transition-behavior: allow-discrete` + fallback `[data-closing]`, `:focus-visible` de alto contraste y soporte `prefers-reduced-motion`.
- `shared.js`: SVGs inline reales (Google 4 colores, GitHub Octocat, gota Blood, isotipo Victor Engineer, marca Artery y 20 iconos stroke), lógica de espacios/pestañas/hibernación, `Ctrl+K` instantáneo (`0 ms`), `Ajustes` y `Novedades` en español claro sin jerga interna.

## Micro-interacciones incluidas en las 3 direcciones

- **Recargar:** giro de 360° con resorte + barrido carmesí de `2px` en el borde superior.
- **Inicio:** rebote táctil y transición a la pantalla de inicio.
- **Barra lateral:** colapso y expansión fluidos (`Ctrl+B`).
- **Personal | Trabajo:** indicador deslizante + transición suave de pestañas.
- **Marcador (estrella):** estallido de escala, relleno carmesí, anillo y chispas radiales.
- **Pestañas:** favicons SVG reales, indicador activo deslizante, luna para hibernadas, `+ Nueva pestaña` (`Ctrl+T`) y cierre discreto.
- **Paleta `Ctrl+K`:** apertura instantánea (`0 ms`), filtrado en vivo y soporte `ArrowUp`/`ArrowDown`/`Enter`/`Escape` + ratón.
- **Ajustes:** selector vivo de 3 temas, control deslizante `Eco | Balanceado` sin halos difusos, interruptores cápsula, tarjeta Victor Engineer y comprobación de actualizaciones GitHub.
- **Novedades:** cronología legible por categorías (`Velocidad`, `Diseño`, `Estabilidad`) con filtro interactivo.
- **Pulso Artery:** indicador vivo en la marca y estado de carga.
