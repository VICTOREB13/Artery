/* Artery Design Lab — Shared Interactive Engine & Inline SVGs (Issue #62)
 * Zero external CDN dependencies · Real brand SVGs · Modern Web Guidance fallbacks
 */
(function () {
  'use strict';

  const ICONS = {
    sidebar: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="4" width="18" height="16" rx="3"/><line x1="9" y1="4" x2="9" y2="20"/></svg>',
    back: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M19 12H5"/><path d="m12 19-7-7 7-7"/></svg>',
    forward: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M5 12h14"/><path d="m12 5 7 7-7 7"/></svg>',
    reload: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M21 12a9 9 0 1 1-9-9c2.52 0 4.93 1 6.74 2.74L21 8"/><path d="M21 3v5h-5"/></svg>',
    home: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="m3 10.5 9-7.5 9 7.5"/><path d="M5 9.5V20a1 1 0 0 0 1 1h12a1 1 0 0 0 1-1V9.5"/></svg>',
    star: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><polygon points="12 2.5 15.09 8.76 22 9.76 17 14.63 18.18 21.5 12 18.26 5.82 21.5 7 14.63 2 9.76 8.91 8.76 12 2.5"/></svg>',
    starFill: '<svg class="ico" viewBox="0 0 24 24" fill="currentColor" stroke="currentColor" stroke-width="1.5" stroke-linejoin="round"><polygon points="12 2.5 15.09 8.76 22 9.76 17 14.63 18.18 21.5 12 18.26 5.82 21.5 7 14.63 2 9.76 8.91 8.76 12 2.5"/></svg>',
    plus: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round"><path d="M12 5v14"/><path d="M5 12h14"/></svg>',
    x: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round"><path d="M18 6 6 18"/><path d="m6 6 12 12"/></svg>',
    search: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><circle cx="11" cy="11" r="7.5"/><path d="m20 20-3.8-3.8"/></svg>',
    command: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M15 6v12a3 3 0 1 0 3-3H6a3 3 0 1 0 3 3V6a3 3 0 1 0-3 3h12a3 3 0 1 0-3-3"/></svg>',
    bookmark: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M6 4a2 2 0 0 1 2-2h8a2 2 0 0 1 2 2v17l-6-4-6 4Z"/></svg>',
    history: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M3 12a9 9 0 1 0 3-6.7L3 8"/><path d="M3 3v5h5"/><path d="M12 7v5l3 2"/></svg>',
    download: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3v12"/><path d="m7 10 5 5 5-5"/><path d="M5 21h14"/></svg>',
    sparkles: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="m12 3-1.9 5.8L4.3 10.7l5.8 1.9L12 18.4l1.9-5.8 5.8-1.9-5.8-1.9z"/><path d="M5 3v4"/><path d="M3 5h4"/></svg>',
    settings: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09a1.65 1.65 0 0 0-1-1.51 1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09a1.65 1.65 0 0 0 1.51-1 1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33h.01a1.65 1.65 0 0 0 .99-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51h.01a1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82v.01a1.65 1.65 0 0 0 1.51.99H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1Z"/></svg>',
    palette: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><circle cx="13.5" cy="6.5" r=".8" fill="currentColor"/><circle cx="17.5" cy="10.5" r=".8" fill="currentColor"/><circle cx="8.5" cy="7.5" r=".8" fill="currentColor"/><circle cx="6.5" cy="12.5" r=".8" fill="currentColor"/><path d="M12 2a10 10 0 0 0 0 20 2 2 0 0 0 2-2v-.5a2 2 0 0 1 2-2h1.5A4.5 4.5 0 0 0 22 13a10 10 0 0 0-10-11Z"/></svg>',
    shield: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10Z"/><path d="m9 12 2 2 4-4"/></svg>',
    moon: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M21 12.8A9 9 0 1 1 11.2 3a7 7 0 0 0 9.8 9.8Z"/></svg>',
    panelTop: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="4" width="18" height="16" rx="3"/><line x1="3" y1="9" x2="21" y2="9"/></svg>',
    zap: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><polygon points="13 2 3 14 12 14 11 22 21 10 12 10 13 2"/></svg>',
    external: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><path d="M15 3h6v6"/><path d="M10 14 21 3"/><path d="M18 13v6a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2h6"/></svg>',
    globe: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="9"/><path d="M3 12h18"/><path d="M12 3a15 15 0 0 1 0 18 15 15 0 0 1 0-18Z"/></svg>'
  };

  /* Real crisp brand inline SVGs — Google 4-color G, GitHub Octocat, Blood droplet, VE Isotipo, Artery branch */
  const LOGOS = {
    google: (size = 18) => `<svg class="brand-mark" width="${size}" height="${size}" viewBox="0 0 24 24" aria-hidden="true"><path fill="#4285F4" d="M23.49 12.27c0-.79-.07-1.54-.19-2.27H12v4.51h6.47a5.54 5.54 0 0 1-2.4 3.63v3h3.86c2.26-2.08 3.56-5.15 3.56-8.87Z"/><path fill="#34A853" d="M12 24c3.24 0 5.95-1.08 7.93-2.91l-3.86-3c-1.08.72-2.45 1.16-4.07 1.16-3.13 0-5.78-2.11-6.73-4.96H1.29v3.09A12 12 0 0 0 12 24Z"/><path fill="#FBBC05" d="M5.27 14.29a7.17 7.17 0 0 1 0-4.58V6.62H1.29a12 12 0 0 0 0 10.76l3.98-3.09Z"/><path fill="#EA4335" d="M12 4.75c1.77 0 3.35.61 4.6 1.8l3.42-3.42C17.95 1.19 15.24 0 12 0A12 12 0 0 0 1.29 6.62l3.98 3.09c.95-2.85 3.6-4.96 6.73-4.96Z"/></svg>`,
    github: (size = 18) => `<svg class="brand-mark" width="${size}" height="${size}" viewBox="0 0 24 24" fill="currentColor" aria-hidden="true"><path d="M12 .5A11.5 11.5 0 0 0 .5 12c0 5.08 3.29 9.39 7.86 10.91.58.11.79-.25.79-.55v-1.94c-3.2.69-3.87-1.54-3.87-1.54-.52-1.33-1.28-1.68-1.28-1.68-1.04-.72.08-.7.08-.7 1.15.08 1.76 1.18 1.76 1.18 1.03 1.76 2.69 1.25 3.35.96.1-.75.4-1.25.73-1.54-2.55-.29-5.24-1.28-5.24-5.68 0-1.26.45-2.28 1.18-3.09-.12-.29-.51-1.46.11-3.04 0 0 .97-.31 3.16 1.18a10.96 10.96 0 0 1 5.76 0c2.2-1.49 3.16-1.18 3.16-1.18.62 1.58.23 2.75.11 3.04.74.81 1.18 1.83 1.18 3.09 0 4.41-2.69 5.39-5.25 5.67.41.36.78 1.06.78 2.13v3.16c0 .31.21.67.8.55A11.5 11.5 0 0 0 23.5 12 11.5 11.5 0 0 0 12 .5Z"/></svg>`,
    blood: (size = 18) => `<svg class="brand-mark" width="${size}" height="${size}" viewBox="0 0 24 24" aria-hidden="true"><path fill="#ff2542" d="M12 2.2C9.1 6.7 4.7 11.5 4.7 15.6a7.3 7.3 0 0 0 14.6 0C19.3 11.5 14.9 6.7 12 2.2Z"/></svg>`,
    artery: (size = 24) => `<svg class="brand-mark" width="${size}" height="${size}" viewBox="0 0 32 32" fill="none" aria-hidden="true"><path d="M3 16h9c3.5 0 4.8-7 9.2-7H27" stroke="currentColor" stroke-opacity=".55" stroke-width="2.4" stroke-linecap="round"/><path d="M3 16h9c3.5 0 4.8 7 9.2 7H27" stroke="currentColor" stroke-opacity=".35" stroke-width="2.4" stroke-linecap="round"/><path d="M3 16h24" stroke="#ff2542" stroke-width="2.8" stroke-linecap="round"/><circle cx="12" cy="16" r="3" fill="#ff2542"/><circle cx="27" cy="9" r="1.8" fill="#ff2542"/><circle cx="27" cy="23" r="1.8" fill="currentColor" fill-opacity=".65"/></svg>`,
    ve: (size = 26) => `<svg class="brand-mark" width="${size}" height="${Math.round(size * 0.64)}" viewBox="99.92 322.12 857.84 542.38" aria-hidden="true"><path fill="#EF4444" fill-rule="evenodd" d="M100.552,323.959c13.907-0.662,98.365-1.844,126.606,0.83c33.686,3.188,67.68,13.58,93.693,35.732c6.593,5.613,13.68,11.623,19.291,18.238c11.578,13.652,20.188,29.102,28.102,44.986c15.047,30.195,25.84,62.027,35.601,94.217c11.502,37.943,22.32,76.094,34.023,113.975c7.911,25.605,16.79,50.922,25.349,76.324c1.374,4.076,3.313,7.957,5.064,11.889c0.488,1.119,1.244,2.105,2.177,3.646c1.203-1.449,2.368-2.455,3.048-3.725c3.457-6.504,7.305-12.863,10.076-19.652c14.336-35.111,28.489-70.291,42.494-105.533c16.305-41.025,32.216-82.209,48.625-123.195c10.181-25.441,21.34-50.461,36.124-73.67c13.028-20.447,28.663-38.398,49.703-51.018c19.7-11.824,41.193-18.455,63.866-21.299c22.433-2.813,44.912-2.971,67.383-0.158c5.102,0.637,5.077,0.629,5.092,5.787c0.066,31.242,0.139,62.5,0.205,93.744c0,0.666,0,1.318,0,2.1c-6.413,0.828-12.68,1.48-18.9,2.459c-21.885,3.447-42.325,10.465-60.1,24.197c-13.168,10.189-22.648,23.326-30.429,37.787c-13.181,24.49-23.685,50.221-34.607,75.758c-20.489,47.902-40.62,95.963-61.473,143.709c-12.733,29.129-26.396,57.85-39.909,86.635c-5.303,11.289-11.787,21.988-19.775,31.621c-12.046,14.535-26.843,25.27-45.512,29.393c-26.092,5.762-49.994,1.082-70.982-16.25c-12.915-10.666-21.679-24.488-29.754-38.748C366.113,769.252,351.914,732.438,339,695.1c-11.83-34.205-23.419-68.504-35.31-102.691c-6.516-18.738-13.229-37.377-19.956-56.041c-5.729-15.891-9.76-33.074-18.366-47.734c-4.229-7.195-10.012-15.996-16.492-21.346c-14.462-11.939-33.985-14.822-52.078-16.355c-19.488-1.65-39.325-2.295-58.878-2.904c-23.317-0.73-37.357-0.625-37.375-0.926c-0.623-10.594-0.087-21.389-0.084-31.996c0.004-20.477,0.041-40.955,0.063-61.432C100.533,343.795,100.439,333.912,100.552,323.959z"/><path fill="#EF4444" fill-rule="evenodd" d="M957.406,322.975c0,36.465,0,72.588,0,109.07c-1.002,0-1.922,0-2.836,0c-39.588-0.014-79.173,0.018-118.76-0.039c-15.809-0.023-31.396,1.477-46.439,6.869c-22.67,8.117-36.572,24.813-43.782,48.291c-5.215,16.984-6.468,34.436-6.567,52.033c-0.173,31.246-0.05,62.482-0.05,94.438c0.783-0.99,1.207-1.432,1.524-1.938c26.617-43.84,62.76-75.221,110.568-91.021c25.866-8.549,52.551-10.762,79.54-9.594c7.651,0.33,15.291,1.033,22.927,1.721c4.051,0.363,4.024,0.508,4.028,4.604c0.017,20.768,0.022,41.537,0.056,62.314c0.018,13.971,0.061,27.955,0.094,41.938c0.006,0.971,0,1.938,0,2.99c-7.647-0.535-14.976-1.225-22.322-1.533c-34.197-1.436-67.566,2.832-99.351,16.713c-33.878,14.797-60.336,38.988-80.859,70.48c-0.97,1.486-1.95,2.973-2.802,4.527c-2.513,4.563-1.645,7.428,3.271,8.836c4.126,1.18,8.452,2.039,12.715,2.139c21.363,0.512,42.73,0.936,64.102,1.006c40.73,0.129,81.469-0.01,122.203-0.035c0.945,0,1.893,0,3.091,0c0,38.074,0,75.943,0,114.016c-0.729,0.07-1.458,0.219-2.192,0.219c-63.162-0.016-126.328,0.139-189.488-0.148c-26.08-0.113-50.932-6.014-73.679-19.967c-30.151-18.504-48.949-45.854-58.111-80.717c-4.708-17.906-7.112-36.236-7.481-54.721c-0.654-32.945-0.842-65.898-0.93-98.844c-0.089-31.754-0.19-63.512,0.443-95.256c0.54-26.576,2.862-53.023,10.065-78.73c12.838-45.795,40.382-77.623,83.185-94.863c22.195-8.938,45.33-13.742,69.02-14.23c35.739-0.734,71.499-0.486,107.247-0.59c19.453-0.063,38.914,0,58.369,0.023C955.153,322.975,956.102,322.975,957.406,322.975z"/></svg>`
  };

  /* Human-readable editorial changelog in concise Spanish */
  const RELEASES = [
    {
      version: 'v0.6.0',
      date: '25 dic 2026',
      tag: 'Actual',
      headline: 'Navegación más fluida y nuevo lenguaje visual',
      items: [
        { cat: 'Diseño', text: '20 iconos vectoriales nítidos en 2× HiDPI y 3 temas renovados.' },
        { cat: 'Velocidad', text: 'Hasta 3.3× menos CPU que Chrome con 10 pestañas reales abiertas.' },
        { cat: 'Velocidad', text: 'Solo 443 MB de memoria en 10 pestañas y 374 MB en disco.' },
        { cat: 'Estabilidad', text: 'Ventana web integrada con bordes limpios y cierre seguro al descartar pestañas.' }
      ]
    },
    {
      version: 'v0.5.0',
      date: '25 dic 2026',
      tag: 'Motor',
      headline: 'Doble motor Chromium con arranque instantáneo',
      items: [
        { cat: 'Velocidad', text: 'Motor CEF minimal incluido sin depender de runtimes del sistema.' },
        { cat: 'Estabilidad', text: 'Perfiles separados y cambio limpio entre CEF y WebView2.' },
        { cat: 'Diseño', text: 'Ajustes muestra qué motor está activo en cada sesión.' }
      ]
    },
    {
      version: 'v0.4.0',
      date: '25 dic 2026',
      tag: 'Memoria',
      headline: 'Hibernación automática y bloqueo sin ruido',
      items: [
        { cat: 'Velocidad', text: 'Las pestañas en reposo bajan a 0 MB y despiertan con un clic.' },
        { cat: 'Estabilidad', text: '3,571 dominios de rastreo bloqueados al instante con pausa por sitio.' },
        { cat: 'Diseño', text: 'Indicador de luna discreto para distinguir pestañas dormidas.' }
      ]
    },
    {
      version: 'v0.3.2',
      date: '24 dic 2026',
      tag: 'Base',
      headline: 'Arranque bajo demanda y actualizaciones seguras',
      items: [
        { cat: 'Velocidad', text: 'Cero procesos secundarios al abrir la pantalla de inicio.' },
        { cat: 'Estabilidad', text: 'Comprobación de nuevas versiones desde GitHub con firma SHA-256.' },
        { cat: 'Diseño', text: 'Identidad Victor Engineer con adaptación automática claro/oscuro.' }
      ]
    }
  ];

  const THEMES = [
    { id: 'dark', name: 'Editorial Dark', swatches: ['#09090b', '#e3e1dd', '#ff2542'], bg: '#0b0b0e', bar: '#2b2b31' },
    { id: 'light', name: 'Editorial Light', swatches: ['#f7f8fa', '#131518', '#c52233'], bg: '#f1f3f7', bar: '#c2cad6' },
    { id: 'hemo', name: 'Hemo Night', swatches: ['#100b1f', '#fbf2f6', '#ff5c8a'], bg: '#19122e', bar: '#4d3b70' }
  ];

  const QUICK_LINKS = [
    { id: 'google', title: 'Google', host: 'google.com', url: 'https://google.com', logo: 'google', desc: 'Búsqueda directa' },
    { id: 'github', title: 'GitHub', host: 'github.com', url: 'https://github.com/VICTOREB13/Artery', logo: 'github', desc: 'Repositorio Artery' },
    { id: 'blood', title: 'Blood Lang', host: 'blood-lang.org', url: 'https://blood-lang.org/', logo: 'blood', desc: 'Lenguaje nativo' }
  ];

  /* Modern Web Guidance: discrete display transition probe */
  let supportsDisplayTransition;
  function canTransitionDisplay() {
    if (supportsDisplayTransition !== undefined) return supportsDisplayTransition;
    if (!window.CSS?.supports?.('transition-behavior', 'allow-discrete') || !document.body) {
      return false;
    }
    const probe = document.createElement('div');
    probe.style.cssText = 'transition: display 1s allow-discrete !important; display: block;';
    document.body.appendChild(probe);
    getComputedStyle(probe).display;
    probe.style.display = 'none';
    supportsDisplayTransition = getComputedStyle(probe).display === 'block';
    probe.remove();
    return supportsDisplayTransition;
  }

  function supportsTopLayerExit() {
    return Boolean(window.CSS?.supports?.('overlay', 'auto') && canTransitionDisplay());
  }

  async function closeTopLayer(dialog) {
    if (!dialog || !dialog.open) return;
    if (!supportsTopLayerExit()) {
      dialog.setAttribute('data-closing', '');
      const anims = dialog.getAnimations({ subtree: true });
      if (anims.length > 0) {
        await Promise.race([
          Promise.allSettled(anims.map((a) => a.finished)),
          new Promise((r) => setTimeout(r, 420))
        ]);
      }
      if (!dialog.hasAttribute('data-closing')) return;
      dialog.removeAttribute('data-closing');
    }
    dialog.close();
  }

  async function hideToastEl(el) {
    if (!el || el.hidden) return;
    if (canTransitionDisplay()) {
      el.hidden = true;
      return;
    }
    el.setAttribute('data-closing', '');
    const anims = el.getAnimations();
    if (anims.length > 0) {
      await Promise.race([
        Promise.allSettled(anims.map((a) => a.finished)),
        new Promise((r) => setTimeout(r, 320))
      ]);
    }
    if (el.hasAttribute('data-closing')) {
      el.removeAttribute('data-closing');
      el.hidden = true;
    }
  }

  function prefersReducedMotion() {
    return window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  }

  /* Compositor-only sliding pill positioning via untransformed layout metrics
   * (immune to scale() transforms during @starting-style dialog entrances) */
  function positionPill(pill, target, container) {
    if (!pill || !target || !container) return;
    const w = target.offsetWidth;
    const h = target.offsetHeight;
    if (w === 0 || h === 0) return;
    const x = target.offsetLeft - 3;
    const y = target.offsetTop - 3;
    pill.style.width = `${w}px`;
    pill.style.height = `${h}px`;
    pill.style.transform = `translate3d(${x}px, ${y}px, 0)`;
    pill.dataset.ready = '1';
  }

  function positionFreePill(pill, target, container, offsetX = 0, offsetY = 0) {
    if (!pill || !target || !container) return;
    const w = target.offsetWidth;
    const h = target.offsetHeight;
    if (w === 0 || h === 0) {
      pill.style.opacity = '0';
      return;
    }
    const x = target.offsetLeft - offsetX;
    const y = target.offsetTop - offsetY;
    pill.style.opacity = '1';
    pill.style.width = `${w}px`;
    pill.style.height = `${h}px`;
    pill.style.transform = `translate3d(${x}px, ${y}px, 0)`;
  }

  /* Trigger CSS keyframe animation cleanly so repeat clicks replay */
  function replayClass(el, cls) {
    if (!el) return;
    el.classList.remove(cls);
    void el.offsetWidth;
    el.classList.add(cls);
    const onEnd = () => el.classList.remove(cls);
    el.addEventListener('animationend', onEnd, { once: true });
    setTimeout(onEnd, 750);
  }

  function createInitialState() {
    return {
      theme: 'dark',
      sidebarOpen: true,
      compactMode: false,
      trackerBlock: true,
      pausedHosts: {},
      perfMode: 'eco',
      blockedCount: 14,
      updateState: 'idle',
      workspace: 'personal',
      changelogFilter: 'Todas',
      nextTabId: 10,
      bookmarks: {
        'https://blood-lang.org/': true,
        'https://github.com/VICTOREB13/Artery': true
      },
      workspaces: {
        personal: {
          activeId: 1,
          tabs: [
            { id: 1, kind: 'start', title: 'Nueva pestaña', url: 'artery://newtab', logo: 'artery', pinned: false, hibernated: false },
            { id: 2, kind: 'blood', title: 'Blood Lang', url: 'https://blood-lang.org/', logo: 'blood', pinned: true, hibernated: false },
            { id: 3, kind: 'github', title: 'Artery · GitHub', url: 'https://github.com/VICTOREB13/Artery', logo: 'github', pinned: true, hibernated: false },
            { id: 4, kind: 'google', title: 'Google', url: 'https://google.com', logo: 'google', pinned: false, hibernated: true }
          ]
        },
        trabajo: {
          activeId: 5,
          tabs: [
            { id: 5, kind: 'github', title: 'Issues #62 · Design', url: 'https://github.com/VICTOREB13/Artery/issues/62', logo: 'github', pinned: true, hibernated: false },
            { id: 6, kind: 'blood', title: 'Docs Blood v0.0.23', url: 'https://blood-lang.org/docs', logo: 'blood', pinned: false, hibernated: false },
            { id: 7, kind: 'google', title: 'Búsqueda Web', url: 'https://google.com/?q=artery+browser', logo: 'google', pinned: false, hibernated: true }
          ]
        }
      },
      history: []
    };
  }

  function hostOf(url) {
    if (!url || url.startsWith('artery://')) return 'newtab';
    try {
      return new URL(url).hostname;
    } catch {
      return url;
    }
  }

  function getActiveWorkspace(state) {
    return state.workspaces[state.workspace];
  }

  function getActiveTab(state) {
    const ws = getActiveWorkspace(state);
    return ws.tabs.find((t) => t.id === ws.activeId) || ws.tabs[0];
  }

  function countHibernated(state) {
    return [...state.workspaces.personal.tabs, ...state.workspaces.trabajo.tabs].filter((t) => t.hibernated).length;
  }

  function renderSimulatedPage(tab, state, config) {
    if (tab.hibernated) {
      return `
        <div class="sim-hibernated">
          <div style="color:var(--accent);opacity:0.9">${ICONS.moon.replace('class="ico"', 'width="32" height="32"')}</div>
          <h2>Pestaña en reposo (0 MB)</h2>
          <p style="margin:0;max-width:340px;font-size:13px">Artery liberó la memoria de <strong>${escapeHtml(tab.title)}</strong> mientras no la usabas.</p>
          <button type="button" class="btn-flat btn-accent" data-action="wake-tab" data-tab-id="${tab.id}">Despertar</button>
        </div>
      `;
    }
    if (tab.kind === 'start') {
      return config.renderStartPage(state, { ICONS, LOGOS, QUICK_LINKS });
    }
    if (tab.kind === 'blood') {
      return `
        <div class="sim-page sim-blood">
          <div class="sim-blood-head">${LOGOS.blood(30)} BLOOD</div>
          <p class="sim-blood-lead">
            un lenguaje <span class="ink-stamp">VELOZ</span> para construir cualquier cosa.<br>
            <span class="ink-stamp">SEGURO</span> con <span class="ink-stamp">EFECTOS TIPADOS</span> y <span class="ink-stamp">VERIFICACIÓN</span>.<br>
            sin garbage collector. incluye <span class="ink-stamp">UI NATIVA</span>.
          </p>
          <div class="sim-blood-cmd">
            <span>Configura Blood desde <span class="accent-url">https://github.com/anomalyco/blood</span> y lee su guía.</span>
            <button type="button" class="btn-flat" style="font-family:var(--font-mono);font-size:11px;padding:4px 9px;background:#1a1a1d;border-color:#2e2e33;color:#e3e1dd" data-action="copy-blood">copiar</button>
          </div>
          <div style="margin-top:34px;font-size:13px;color:#9a9893;display:flex;gap:18px;flex-wrap:wrap">
            <span><strong style="color:#e3e1dd">2.37×</strong> más rápido que ripgrep</span>
            <span>·</span>
            <span><strong style="color:#ff4057">0 GC</strong> pausas</span>
            <span>·</span>
            <span><strong style="color:#e3e1dd">Windows x64</strong> nativo</span>
          </div>
        </div>
      `;
    }
    if (tab.kind === 'github') {
      return `
        <div class="sim-page sim-github">
          <div class="sim-gh-repo">
            ${LOGOS.github(22)}
            <span><span style="color:var(--ink-muted)">VICTOREB13</span> / <strong>Artery</strong></span>
            <span class="sim-gh-pill">${ICONS.star} v0.6.0 · #62</span>
          </div>
          <p style="margin:0;color:var(--ink-muted);max-width:600px">Navegador nativo para Windows con motor Chromium dual (CEF minimal / WebView2) e interfaz GPU escrita en Blood.</p>
          <div class="sim-gh-grid">
            <div class="sim-gh-stat"><strong>443 MB</strong><span>RAM en 10 pestañas (-69% vs Chrome)</span></div>
            <div class="sim-gh-stat"><strong>3.3×</strong><span>Menos CPU en uso sostenido</span></div>
            <div class="sim-gh-stat"><strong>374 MB</strong><span>Instalación autocontenida en disco</span></div>
            <div class="sim-gh-stat"><strong>3,571</strong><span>Dominios rastreadores bloqueados</span></div>
          </div>
        </div>
      `;
    }
    return `
      <div class="sim-page sim-google">
        <div class="sim-google-logo">
          <span style="color:#4285F4">G</span><span style="color:#EA4335">o</span><span style="color:#FBBC05">o</span><span style="color:#4285F4">g</span><span style="color:#34A853">l</span><span style="color:#EA4335">e</span>
        </div>
        <form class="sim-google-bar" data-google-form="1">
          ${ICONS.search}
          <input type="search" placeholder="Buscar en Google o probar Artery..." aria-label="Buscar en Google">
          <button type="submit" class="btn-flat btn-accent" style="padding:5px 12px">Buscar</button>
        </form>
        <div style="font-size:12px;color:var(--ink-faint)">Vista interactiva local · Cero conexiones externas</div>
      </div>
    `;
  }

  function escapeHtml(str) {
    return String(str).replace(/[&<>"']/g, (m) => ({
      '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'
    }[m]));
  }

  function buildSettingsMarkup(state, config) {
    const activeTab = getActiveTab(state);
    const host = hostOf(activeTab.url);
    const isPaused = Boolean(state.pausedHosts[host]);
    const hibCount = countHibernated(state);
    const engineLabel = state.perfMode === 'eco' ? 'CEF minimal · Eco' : 'CEF minimal · Balanceado';
    const updateText = state.updateState === 'checking'
      ? 'Consultando GitHub Releases…'
      : state.updateState === 'available'
        ? 'Disponible: Artery v0.7.0-preview'
        : 'Al día · Artery v0.6.0';

    return `
      <div class="brand-card">
        <div>
          <div class="brand-lockup">
            ${LOGOS.ve(34)}
            <div class="brand-ve-text">
              <span>Victor</span>
              <span>Engineer</span>
            </div>
          </div>
          <div class="brand-meta">Artery v0.6.0 · ${engineLabel} · UI en Blood</div>
        </div>
        <div class="brand-actions">
          <button type="button" class="btn-flat" data-action="open-github">${LOGOS.github(14)} GitHub</button>
          <button type="button" class="btn-flat" data-action="open-changelog">${ICONS.sparkles} Novedades</button>
        </div>
      </div>

      <section class="settings-section">
        <span class="settings-label">Apariencia</span>
        <div class="theme-grid">
          ${THEMES.map((t) => `
            <button type="button" class="theme-card" data-theme-set="${t.id}" aria-pressed="${state.theme === t.id}">
              <div class="theme-swatch-bar" style="background:${t.bg}">
                ${t.swatches.map((c) => `<i style="background:${c}"></i>`).join('')}
                <b style="background:${t.bar}"></b>
              </div>
              <span class="theme-card-name">${t.name}</span>
            </button>
          `).join('')}
        </div>
      </section>

      <section class="settings-section">
        <span class="settings-label">Espacio de trabajo</span>
        <div class="toggle-row">
          <div class="toggle-meta">
            <span class="toggle-title">Barra lateral</span>
            <span class="toggle-desc">Pestañas verticales y espacios Personal / Trabajo.</span>
          </div>
          <button type="button" class="switch" role="switch" aria-checked="${state.sidebarOpen}" aria-label="Mostrar barra lateral" data-toggle="sidebar"></button>
        </div>
        <div class="toggle-row">
          <div class="toggle-meta">
            <span class="toggle-title">Modo compacto</span>
            <span class="toggle-desc">Aprovecha toda la altura ocultando la barra superior.</span>
          </div>
          <button type="button" class="switch" role="switch" aria-checked="${state.compactMode}" aria-label="Activar modo compacto" data-toggle="compact"></button>
        </div>
      </section>

      <section class="settings-section">
        <span class="settings-label">Rendimiento y privacidad</span>
        <div class="sliding-track perf-seg" data-perf-track="1">
          <div class="sliding-pill" data-perf-pill="1"></div>
          <button type="button" data-perf-set="eco" aria-pressed="${state.perfMode === 'eco'}">Eco</button>
          <button type="button" data-perf-set="balanced" aria-pressed="${state.perfMode === 'balanced'}">Balanceado</button>
        </div>
        <div class="toggle-row">
          <div class="toggle-meta">
            <span class="toggle-title">Bloqueo de rastreadores</span>
            <span class="toggle-desc">3,571 dominios filtrados sin extensiones.</span>
          </div>
          <button type="button" class="switch" role="switch" aria-checked="${state.trackerBlock}" aria-label="Activar bloqueo de rastreadores" data-toggle="trackers"></button>
        </div>
        <div class="toggle-row">
          <div class="toggle-meta">
            <span class="toggle-title">Pausar en ${escapeHtml(host)}</span>
            <span class="toggle-desc">${isPaused ? 'Protección pausada en este dominio.' : 'Protección activa en este sitio.'}</span>
          </div>
          <button type="button" class="switch" role="switch" aria-checked="${isPaused}" aria-label="Pausar bloqueo en este host" data-toggle="pause-host"></button>
        </div>
        <div class="perf-stats-row">
          <span>Hibernadas: ${hibCount} · Bloqueados: ${state.blockedCount}</span>
          <span>Motor: CEF minimal</span>
        </div>
        <div class="perf-actions">
          <button type="button" class="btn-flat" data-action="hibernate-inactive">${ICONS.moon} Hibernar</button>
          <button type="button" class="btn-flat" data-action="free-ram">${ICONS.zap} Liberar</button>
        </div>
      </section>

      <section class="settings-section">
        <span class="settings-label">Actualizaciones GitHub</span>
        <div class="update-card">
          <div class="update-status">
            <span class="update-badge ${state.updateState === 'available' ? 'has-update' : ''}"></span>
            <span>${updateText}</span>
          </div>
          <button type="button" class="btn-flat ${state.updateState === 'available' ? 'btn-accent' : ''}" data-action="check-updates">
            ${state.updateState === 'checking' ? 'Buscando…' : state.updateState === 'available' ? 'Ver notas' : 'Revisar'}
          </button>
        </div>
      </section>
    `;
  }

  function buildChangelogMarkup(state, config) {
    const cats = ['Todas', 'Velocidad', 'Diseño', 'Estabilidad'];
    const filtered = RELEASES.map((r) => ({
      ...r,
      items: state.changelogFilter === 'Todas'
        ? r.items
        : r.items.filter((i) => i.cat === state.changelogFilter)
    })).filter((r) => r.items.length > 0);

    return `
      <div style="display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap">
        <div class="cl-filter-row" role="group" aria-label="Filtrar novedades por categoría">
          ${cats.map((c) => `<button type="button" class="cl-filter-btn" data-cl-filter="${c}" aria-pressed="${state.changelogFilter === c}">${c}</button>`).join('')}
        </div>
        <span style="font-family:var(--font-mono);font-size:11.5px;color:var(--ink-faint)">${filtered.reduce((n, r) => n + r.items.length, 0)} mejoras</span>
      </div>
      ${config.renderChangelog(filtered)}
    `;
  }

  function buildPaletteCommands(state) {
    const allTabs = [
      ...state.workspaces.personal.tabs.map((t) => ({ ...t, ws: 'personal' })),
      ...state.workspaces.trabajo.tabs.map((t) => ({ ...t, ws: 'trabajo' }))
    ];
    const items = [
      { id: 'new-tab', group: 'Acción', title: 'Nueva pestaña', sub: 'Abrir pantalla de inicio', kbd: 'Ctrl+T', icon: ICONS.plus },
      { id: 'open-settings', group: 'Panel', title: 'Abrir Ajustes', sub: 'Temas, rendimiento y actualizaciones', kbd: 'Alt+,', icon: ICONS.settings },
      { id: 'open-changelog', group: 'Panel', title: 'Ver Novedades', sub: 'Resumen de cambios por versión', kbd: '', icon: ICONS.sparkles },
      { id: 'toggle-sidebar', group: 'Vista', title: state.sidebarOpen ? 'Ocultar barra lateral' : 'Mostrar barra lateral', sub: 'Cambiar espacio vertical', kbd: 'Ctrl+B', icon: ICONS.sidebar },
      { id: 'toggle-compact', group: 'Vista', title: state.compactMode ? 'Desactivar modo compacto' : 'Activar modo compacto', sub: 'Mostrar u ocultar barra superior', kbd: '', icon: ICONS.panelTop },
      { id: 'theme-dark', group: 'Tema', title: 'Tema: Editorial Dark', sub: 'Obsidiana y carmesí', kbd: '', icon: ICONS.palette },
      { id: 'theme-light', group: 'Tema', title: 'Tema: Editorial Light', sub: 'Papel limpio de alto contraste', kbd: '', icon: ICONS.palette },
      { id: 'theme-hemo', group: 'Tema', title: 'Tema: Hemo Night', sub: 'Nocturno violeta y rosa', kbd: '', icon: ICONS.palette },
      { id: 'hibernate', group: 'Memoria', title: 'Hibernar pestañas inactivas', sub: 'Baja pestañas en reposo a 0 MB', kbd: '', icon: ICONS.moon },
      { id: 'ws-personal', group: 'Espacio', title: 'Ir a Personal', sub: 'Cambiar espacio de trabajo', kbd: '', icon: ICONS.home },
      { id: 'ws-trabajo', group: 'Espacio', title: 'Ir a Trabajo', sub: 'Cambiar espacio de trabajo', kbd: '', icon: ICONS.globe },
      { id: 'site-google', group: 'Ir a', title: 'Google', sub: 'google.com', kbd: '', icon: LOGOS.google(15) },
      { id: 'site-github', group: 'Ir a', title: 'GitHub · Artery', sub: 'github.com/VICTOREB13/Artery', kbd: '', icon: LOGOS.github(15) },
      { id: 'site-blood', group: 'Ir a', title: 'Blood Lang', sub: 'blood-lang.org', kbd: '', icon: LOGOS.blood(15) },
      ...allTabs.map((t) => ({
        id: `tab:${t.ws}:${t.id}`,
        group: 'Pestaña',
        title: t.title,
        sub: `${t.ws === 'personal' ? 'Personal' : 'Trabajo'} · ${t.url}${t.hibernated ? ' · en reposo' : ''}`,
        kbd: '',
        icon: t.logo === 'google' ? LOGOS.google(14) : t.logo === 'github' ? LOGOS.github(14) : t.logo === 'blood' ? LOGOS.blood(14) : LOGOS.artery(16)
      }))
    ];
    return items;
  }

  function initArteryLab(config) {
    const state = createInitialState();
    let toastTimer = null;
    let paletteIndex = 0;
    let paletteFiltered = [];

    const root = document.documentElement;
    root.dataset.theme = state.theme;

    const app = document.getElementById('app');
    app.innerHTML = config.shellMarkup(ICONS, LOGOS);

    const loadBar = document.getElementById('load-bar');
    const sidebar = document.getElementById('sidebar');
    const tabListWrap = document.getElementById('tab-list-wrap');
    const tabList = document.getElementById('tab-list');
    const pinnedGrid = document.getElementById('pinned-grid');
    const tabIndicator = document.getElementById('tab-indicator');
    const wsTrack = document.getElementById('ws-track');
    const wsPill = document.getElementById('ws-pill');
    const viewport = document.getElementById('viewport');
    const omniboxInput = document.getElementById('omnibox-input');
    const omniboxSecure = document.getElementById('omnibox-secure');
    const starBtn = document.getElementById('btn-star');
    const themeLabel = document.getElementById('theme-pill-label');
    const updateDot = document.getElementById('update-dot');
    const toastEl = document.getElementById('lab-toast');

    const dlgSettings = document.getElementById('dlg-settings');
    const dlgChangelog = document.getElementById('dlg-changelog');
    const dlgPalette = document.getElementById('dlg-palette');
    const paletteInput = document.getElementById('palette-input');
    const paletteList = document.getElementById('palette-list');

    function showToast(msg) {
      if (!toastEl) return;
      clearTimeout(toastTimer);
      toastEl.innerHTML = `<span class="pulse-dot" style="width:6px;height:6px"></span><span>${escapeHtml(msg)}</span>`;
      toastEl.removeAttribute('data-closing');
      toastEl.hidden = false;
      toastTimer = setTimeout(() => hideToastEl(toastEl), 2400);
    }

    function sweepLoading() {
      if (!loadBar) return;
      app.classList.add('is-loading');
      loadBar.classList.remove('is-sweeping');
      void loadBar.offsetWidth;
      loadBar.classList.add('is-sweeping');
      setTimeout(() => app.classList.remove('is-loading'), 700);
    }

    function applyTheme(id) {
      state.theme = id;
      root.dataset.theme = id;
      const t = THEMES.find((x) => x.id === id) || THEMES[0];
      if (themeLabel) themeLabel.textContent = t.name;
      if (dlgSettings && dlgSettings.open) {
        renderSettings();
      }
      showToast(`Tema: ${t.name}`);
    }

    function syncWorkspacePill() {
      const activeBtn = wsTrack?.querySelector(`[data-ws="${state.workspace}"]`);
      positionPill(wsPill, activeBtn, wsTrack);
    }

    function syncTabIndicator() {
      if (!tabIndicator || !tabList) return;
      const active = tabList.querySelector('[aria-selected="true"]');
      if (!active) {
        tabIndicator.style.opacity = '0';
        return;
      }
      positionFreePill(tabIndicator, active, tabList);
    }

    function syncPerfPill() {
      const track = dlgSettings?.querySelector('[data-perf-track]');
      const pill = dlgSettings?.querySelector('[data-perf-pill]');
      const active = track?.querySelector(`[data-perf-set="${state.perfMode}"]`);
      positionPill(pill, active, track);
    }

    function renderTabs() {
      const ws = getActiveWorkspace(state);
      const pinned = ws.tabs.filter((t) => t.pinned);
      const regular = ws.tabs.filter((t) => !t.pinned);

      if (pinnedGrid) {
        pinnedGrid.innerHTML = pinned.map((t) => `
          <button type="button" class="pinned-tile" data-tab-id="${t.id}" aria-selected="${t.id === ws.activeId}" title="${escapeHtml(t.title)}">
            ${t.logo === 'google' ? LOGOS.google(16) : t.logo === 'github' ? LOGOS.github(16) : t.logo === 'blood' ? LOGOS.blood(16) : LOGOS.artery(16)}
            <span class="pinned-title">${escapeHtml(t.title.split('·')[0].trim())}</span>
          </button>
        `).join('');
      }

      if (tabList) {
        const listHtml = regular.map((t, idx) => `
          <div class="tab-row" role="tab" tabindex="${t.id === ws.activeId ? '0' : '-1'}" data-tab-id="${t.id}" aria-selected="${t.id === ws.activeId}" data-hibernated="${t.hibernated}">
            ${config.tabPrefix ? config.tabPrefix(idx, t) : ''}
            <span class="tab-fav">${t.logo === 'google' ? LOGOS.google(14) : t.logo === 'github' ? LOGOS.github(14) : t.logo === 'blood' ? LOGOS.blood(14) : LOGOS.artery(15)}</span>
            <span class="tab-name">${escapeHtml(t.title)}</span>
            ${t.hibernated ? `<span class="tab-moon" title="En reposo (0 MB)">${ICONS.moon}</span>` : ''}
            <button type="button" class="tab-close" data-close-tab="${t.id}" aria-label="Cerrar ${escapeHtml(t.title)}">${ICONS.x}</button>
          </div>
        `).join('');
        tabList.innerHTML = (tabIndicator ? '' : '') + listHtml;
        if (tabIndicator) tabList.prepend(tabIndicator);
      }

      wsTrack?.querySelectorAll('[data-ws]').forEach((b) => {
        b.setAttribute('aria-pressed', String(b.dataset.ws === state.workspace));
      });

      requestAnimationFrame(() => {
        syncWorkspacePill();
        syncTabIndicator();
      });
    }

    function renderViewport() {
      const tab = getActiveTab(state);
      viewport.innerHTML = renderSimulatedPage(tab, state, config);
      if (omniboxInput) {
        omniboxInput.value = tab.kind === 'start' ? '' : tab.url;
      }
      if (omniboxSecure) {
        omniboxSecure.innerHTML = tab.kind === 'start'
          ? '<span class="pulse-dot"></span>'
          : `<span style="color:var(--ok);display:inline-flex">${ICONS.shield}</span>`;
      }
      if (starBtn) {
        const isSaved = Boolean(state.bookmarks[tab.url]);
        starBtn.setAttribute('aria-pressed', String(isSaved));
        const iconSlot = starBtn.querySelector('.star-icon');
        if (iconSlot) iconSlot.innerHTML = isSaved ? ICONS.starFill : ICONS.star;
      }
    }

    function renderShellState() {
      app.dataset.sidebar = state.sidebarOpen ? 'open' : 'closed';
      app.dataset.compact = state.compactMode ? 'on' : 'off';
      if (sidebar) sidebar.setAttribute('aria-hidden', String(!state.sidebarOpen));
      const sideBtn = document.getElementById('btn-sidebar');
      if (sideBtn) sideBtn.setAttribute('aria-pressed', String(state.sidebarOpen));
      if (updateDot) updateDot.hidden = state.updateState !== 'available';
      const t = THEMES.find((x) => x.id === state.theme) || THEMES[0];
      if (themeLabel) themeLabel.textContent = t.name;
    }

    function renderAll() {
      renderShellState();
      renderTabs();
      renderViewport();
    }

    function renderSettings() {
      const body = dlgSettings.querySelector('.dlg-body');
      body.innerHTML = buildSettingsMarkup(state, config);
      requestAnimationFrame(syncPerfPill);
    }

    function renderChangelog() {
      const body = dlgChangelog.querySelector('.dlg-body');
      body.innerHTML = buildChangelogMarkup(state, config);
    }

    function openSettings() {
      if (dlgChangelog.open) dlgChangelog.close();
      renderSettings();
      dlgSettings.removeAttribute('data-closing');
      if (!dlgSettings.open) dlgSettings.showModal();
      requestAnimationFrame(syncPerfPill);
    }

    function openChangelog() {
      if (dlgSettings.open) dlgSettings.close();
      renderChangelog();
      dlgChangelog.removeAttribute('data-closing');
      if (!dlgChangelog.open) dlgChangelog.showModal();
    }

    /* Instant 0ms Raycast-style Ctrl+K Command Palette */
    function renderPaletteList() {
      const q = (paletteInput.value || '').trim().toLowerCase();
      const all = buildPaletteCommands(state);
      paletteFiltered = q
        ? all.filter((item) => (`${item.title} ${item.sub} ${item.group}`).toLowerCase().includes(q))
        : all.slice(0, 9);
      if (paletteIndex >= paletteFiltered.length) paletteIndex = Math.max(0, paletteFiltered.length - 1);

      if (paletteFiltered.length === 0) {
        paletteList.innerHTML = '<li class="palette-empty">Sin coincidencias. Prueba otra búsqueda.</li>';
        paletteInput.removeAttribute('aria-activedescendant');
        return;
      }

      paletteList.innerHTML = paletteFiltered.map((item, idx) => `
        <li class="palette-item" id="pal-opt-${idx}" role="option" aria-selected="${idx === paletteIndex}" data-pal-idx="${idx}">
          <span class="palette-item-icon">${item.icon}</span>
          <span class="palette-item-text">
            <span class="palette-item-title">${escapeHtml(item.title)}</span>
            <span class="palette-item-sub">${escapeHtml(item.sub)}</span>
          </span>
          ${item.kbd ? `<span class="kbd">${item.kbd}</span>` : `<span style="font-size:10.5px;color:var(--ink-faint);font-family:var(--font-mono)">${item.group}</span>`}
        </li>
      `).join('');

      const activeOpt = document.getElementById(`pal-opt-${paletteIndex}`);
      if (activeOpt) {
        paletteInput.setAttribute('aria-activedescendant', activeOpt.id);
        activeOpt.scrollIntoView({ block: 'nearest' });
      }
    }

    function openPalette() {
      if (dlgSettings.open) dlgSettings.close();
      if (dlgChangelog.open) dlgChangelog.close();
      paletteInput.value = '';
      paletteIndex = 0;
      if (!dlgPalette.open) dlgPalette.showModal();
      renderPaletteList();
      paletteInput.focus();
    }

    function closePalette() {
      if (dlgPalette.open) dlgPalette.close();
    }

    function runPaletteItem(item) {
      closePalette();
      if (!item) return;
      if (item.id === 'new-tab') return createTab('start', 'Nueva pestaña', 'artery://newtab', 'artery');
      if (item.id === 'open-settings') return openSettings();
      if (item.id === 'open-changelog') return openChangelog();
      if (item.id === 'toggle-sidebar') return toggleSidebar();
      if (item.id === 'toggle-compact') return toggleCompact();
      if (item.id === 'theme-dark') return applyTheme('dark');
      if (item.id === 'theme-light') return applyTheme('light');
      if (item.id === 'theme-hemo') return applyTheme('hemo');
      if (item.id === 'hibernate') return hibernateInactive();
      if (item.id === 'ws-personal') return switchWorkspace('personal');
      if (item.id === 'ws-trabajo') return switchWorkspace('trabajo');
      if (item.id === 'site-google') return navigateActive('google', 'Google', 'https://google.com', 'google');
      if (item.id === 'site-github') return navigateActive('github', 'Artery · GitHub', 'https://github.com/VICTOREB13/Artery', 'github');
      if (item.id === 'site-blood') return navigateActive('blood', 'Blood Lang', 'https://blood-lang.org/', 'blood');
      if (item.id.startsWith('tab:')) {
        const [, wsName, idStr] = item.id.split(':');
        if (wsName !== state.workspace) switchWorkspace(wsName);
        selectTab(Number(idStr));
      }
    }

    function switchWorkspace(wsName) {
      if (wsName === state.workspace) return;
      const dir = wsName === 'trabajo' ? '12px' : '-12px';
      state.workspace = wsName;
      wsTrack?.querySelectorAll('[data-ws]').forEach((b) => {
        b.setAttribute('aria-pressed', String(b.dataset.ws === state.workspace));
      });
      syncWorkspacePill();
      if (tabListWrap && !prefersReducedMotion()) {
        tabListWrap.style.setProperty('--switch-dir', dir);
        tabListWrap.classList.add('is-switching');
        setTimeout(() => {
          renderTabs();
          renderViewport();
          tabListWrap.classList.remove('is-switching');
        }, 120);
      } else {
        renderTabs();
        renderViewport();
      }
      sweepLoading();
    }

    function selectTab(id) {
      const ws = getActiveWorkspace(state);
      const tab = ws.tabs.find((t) => t.id === id);
      if (!tab) return;
      ws.activeId = id;
      const woke = tab.hibernated;
      if (woke) {
        tab.hibernated = false;
        showToast(`Pestaña reactivada: ${tab.title}`);
      }
      renderTabs();
      renderViewport();
      sweepLoading();
    }

    function createTab(kind, title, url, logo) {
      const ws = getActiveWorkspace(state);
      const tab = { id: state.nextTabId++, kind, title, url, logo, pinned: false, hibernated: false };
      ws.tabs.push(tab);
      ws.activeId = tab.id;
      renderTabs();
      renderViewport();
      if (kind !== 'start') sweepLoading();
      showToast(`Pestaña creada: ${title}`);
    }

    function closeTab(id) {
      const ws = getActiveWorkspace(state);
      if (ws.tabs.length <= 1) {
        ws.tabs[0] = { id: state.nextTabId++, kind: 'start', title: 'Nueva pestaña', url: 'artery://newtab', logo: 'artery', pinned: false, hibernated: false };
        ws.activeId = ws.tabs[0].id;
        renderTabs();
        renderViewport();
        return;
      }
      const idx = ws.tabs.findIndex((t) => t.id === id);
      if (idx === -1) return;
      ws.tabs.splice(idx, 1);
      if (ws.activeId === id) {
        ws.activeId = ws.tabs[Math.max(0, idx - 1)].id;
      }
      renderTabs();
      renderViewport();
    }

    function navigateActive(kind, title, url, logo) {
      const tab = getActiveTab(state);
      tab.kind = kind;
      tab.title = title;
      tab.url = url;
      tab.logo = logo;
      tab.hibernated = false;
      state.history.unshift({ title, url });
      state.history = state.history.slice(0, 8);
      renderTabs();
      renderViewport();
      sweepLoading();
    }

    function toggleSidebar() {
      state.sidebarOpen = !state.sidebarOpen;
      renderShellState();
      if (dlgSettings.open) renderSettings();
      setTimeout(() => { syncWorkspacePill(); syncTabIndicator(); }, 280);
    }

    function toggleCompact() {
      state.compactMode = !state.compactMode;
      renderShellState();
      if (dlgSettings.open) renderSettings();
      showToast(state.compactMode ? 'Modo compacto activo' : 'Barra superior visible');
    }

    function hibernateInactive() {
      const ws = getActiveWorkspace(state);
      let count = 0;
      for (const t of ws.tabs) {
        if (t.id !== ws.activeId && t.kind !== 'start' && !t.hibernated) {
          t.hibernated = true;
          count++;
        }
      }
      renderTabs();
      if (dlgSettings.open) renderSettings();
      showToast(count > 0 ? `${count} pestaña(s) enviadas a reposo` : 'Sin pestañas activas para hibernar');
    }

    function triggerReload() {
      const btn = document.getElementById('btn-reload');
      replayClass(btn, 'is-spinning');
      sweepLoading();
      showToast('Recargando página…');
    }

    function triggerHome() {
      const btn = document.getElementById('btn-home');
      replayClass(btn, 'is-bouncing');
      navigateActive('start', 'Nueva pestaña', 'artery://newtab', 'artery');
    }

    function triggerStar() {
      const tab = getActiveTab(state);
      const next = !state.bookmarks[tab.url];
      state.bookmarks[tab.url] = next;
      starBtn.setAttribute('aria-pressed', String(next));
      const iconSlot = starBtn.querySelector('.star-icon');
      if (iconSlot) iconSlot.innerHTML = next ? ICONS.starFill : ICONS.star;
      if (next) {
        replayClass(starBtn, 'is-bursting');
        showToast('Guardado en marcadores');
      } else {
        showToast('Eliminado de marcadores');
      }
    }

    function handleQuerySubmit(raw) {
      const q = (raw || '').trim();
      if (!q) return;
      const lower = q.toLowerCase();
      if (lower.includes('blood')) return navigateActive('blood', 'Blood Lang', 'https://blood-lang.org/', 'blood');
      if (lower.includes('git')) return navigateActive('github', 'Artery · GitHub', 'https://github.com/VICTOREB13/Artery', 'github');
      navigateActive('google', `Google: ${q}`, `https://google.com/search?q=${encodeURIComponent(q)}`, 'google');
    }

    /* Event Delegation */
    document.addEventListener('click', (e) => {
      const closeTabBtn = e.target.closest('[data-close-tab]');
      if (closeTabBtn) {
        e.stopPropagation();
        return closeTab(Number(closeTabBtn.dataset.closeTab));
      }

      const tabEl = e.target.closest('[data-tab-id]');
      if (tabEl && !e.target.closest('[data-action="wake-tab"]')) {
        return selectTab(Number(tabEl.dataset.tabId));
      }

      const wsBtn = e.target.closest('[data-ws]');
      if (wsBtn) return switchWorkspace(wsBtn.dataset.ws);

      const quickBtn = e.target.closest('[data-quick]');
      if (quickBtn) {
        const ql = QUICK_LINKS.find((x) => x.id === quickBtn.dataset.quick);
        if (ql) navigateActive(ql.id, ql.title, ql.url, ql.logo);
        return;
      }

      const themeSet = e.target.closest('[data-theme-set]');
      if (themeSet) return applyTheme(themeSet.dataset.themeSet);

      const perfSet = e.target.closest('[data-perf-set]');
      if (perfSet) {
        state.perfMode = perfSet.dataset.perfSet;
        dlgSettings.querySelectorAll('[data-perf-set]').forEach((b) => {
          b.setAttribute('aria-pressed', String(b.dataset.perfSet === state.perfMode));
        });
        syncPerfPill();
        showToast(state.perfMode === 'eco' ? 'Perfil Eco activado' : 'Perfil Balanceado activado');
        return;
      }

      const clFilter = e.target.closest('[data-cl-filter]');
      if (clFilter) {
        state.changelogFilter = clFilter.dataset.clFilter;
        return renderChangelog();
      }

      const toggleEl = e.target.closest('[data-toggle]');
      if (toggleEl) {
        const key = toggleEl.dataset.toggle;
        if (key === 'sidebar') return toggleSidebar();
        if (key === 'compact') return toggleCompact();
        if (key === 'trackers') {
          state.trackerBlock = !state.trackerBlock;
          renderSettings();
          showToast(state.trackerBlock ? 'Bloqueo de rastreadores activo' : 'Bloqueo desactivado');
          return;
        }
        if (key === 'pause-host') {
          const h = hostOf(getActiveTab(state).url);
          state.pausedHosts[h] = !state.pausedHosts[h];
          renderSettings();
          showToast(state.pausedHosts[h] ? `Pausado en ${h}` : `Reactivado en ${h}`);
          return;
        }
      }

      const palItem = e.target.closest('[data-pal-idx]');
      if (palItem) return runPaletteItem(paletteFiltered[Number(palItem.dataset.palIdx)]);

      const act = e.target.closest('[data-action]');
      if (act) {
        const a = act.dataset.action;
        if (a === 'sidebar') return toggleSidebar();
        if (a === 'back') { sweepLoading(); return showToast('Historial anterior'); }
        if (a === 'forward') { sweepLoading(); return showToast('Historial siguiente'); }
        if (a === 'reload') return triggerReload();
        if (a === 'home') return triggerHome();
        if (a === 'star') return triggerStar();
        if (a === 'new-tab') return createTab('start', 'Nueva pestaña', 'artery://newtab', 'artery');
        if (a === 'open-palette') return openPalette();
        if (a === 'open-settings') return openSettings();
        if (a === 'open-changelog') return openChangelog();
        if (a === 'toggle-compact') return toggleCompact();
        if (a === 'cycle-theme') {
          const order = ['dark', 'light', 'hemo'];
          return applyTheme(order[(order.indexOf(state.theme) + 1) % order.length]);
        }
        if (a === 'open-github') {
          if (dlgSettings.open) closeTopLayer(dlgSettings);
          return navigateActive('github', 'Artery · GitHub', 'https://github.com/VICTOREB13/Artery', 'github');
        }
        if (a === 'bookmarks') return showToast(`${Object.values(state.bookmarks).filter(Boolean).length} marcadores guardados`);
        if (a === 'history') return showToast(state.history.length ? `Último: ${state.history[0].title}` : 'Sin historial reciente');
        if (a === 'import') return showToast('Importador Chrome / Edge listo');
        if (a === 'wake-tab') return selectTab(Number(act.dataset.tabId));
        if (a === 'hibernate-inactive') return hibernateInactive();
        if (a === 'free-ram') {
          state.blockedCount += 3;
          if (dlgSettings.open) renderSettings();
          return showToast('Memoria compactada · ~64 MB liberados');
        }
        if (a === 'check-updates') {
          if (state.updateState === 'available') return openChangelog();
          state.updateState = 'checking';
          renderSettings();
          setTimeout(() => {
            state.updateState = 'available';
            renderShellState();
            if (dlgSettings.open) renderSettings();
            showToast('Artery v0.7.0-preview detectado');
          }, 550);
          return;
        }
        if (a === 'copy-blood') {
          navigator.clipboard?.writeText('https://github.com/anomalyco/blood').catch(() => {});
          return showToast('Enlace copiado');
        }
        if (a === 'close-settings') return closeTopLayer(dlgSettings);
        if (a === 'close-changelog') return closeTopLayer(dlgChangelog);
        if (a === 'close-palette') return closePalette();
      }
    });

    /* Mouse hover tracks active selection inside Ctrl+K Command Palette */
    paletteList.addEventListener('pointermove', (e) => {
      const item = e.target.closest('[data-pal-idx]');
      if (!item) return;
      const idx = Number(item.dataset.palIdx);
      if (idx === paletteIndex) return;
      paletteIndex = idx;
      paletteList.querySelectorAll('.palette-item').forEach((el, i) => {
        el.setAttribute('aria-selected', String(i === idx));
      });
      paletteInput.setAttribute('aria-activedescendant', item.id);
    });

    paletteInput.addEventListener('input', () => {
      paletteIndex = 0;
      renderPaletteList();
    });

    paletteInput.addEventListener('keydown', (e) => {
      if (e.key === 'ArrowDown') {
        e.preventDefault();
        if (!paletteFiltered.length) return;
        paletteIndex = (paletteIndex + 1) % paletteFiltered.length;
        renderPaletteList();
      } else if (e.key === 'ArrowUp') {
        e.preventDefault();
        if (!paletteFiltered.length) return;
        paletteIndex = (paletteIndex - 1 + paletteFiltered.length) % paletteFiltered.length;
        renderPaletteList();
      } else if (e.key === 'Enter') {
        e.preventDefault();
        runPaletteItem(paletteFiltered[paletteIndex]);
      } else if (e.key === 'Escape') {
        e.preventDefault();
        closePalette();
      }
    });

    /* Intercept native dialog cancel for smooth exit animation fallback */
    [dlgSettings, dlgChangelog].forEach((dlg) => {
      dlg.addEventListener('cancel', (e) => {
        e.preventDefault();
        closeTopLayer(dlg);
      });
      dlg.addEventListener('click', (e) => {
        if (e.target === dlg) closeTopLayer(dlg);
      });
    });

    dlgPalette.addEventListener('click', (e) => {
      if (e.target === dlgPalette) closePalette();
    });

    /* Global forms (Omnibox, StartPage search, simulated Google) */
    document.addEventListener('submit', (e) => {
      const form = e.target;
      if (form.matches('[data-omnibox-form], [data-start-form], [data-google-form]')) {
        e.preventDefault();
        const input = form.querySelector('input');
        handleQuerySubmit(input?.value || '');
      }
    });

    /* Global keyboard shortcuts */
    document.addEventListener('keydown', (e) => {
      const mod = e.ctrlKey || e.metaKey;
      if (mod && e.key.toLowerCase() === 'k') {
        e.preventDefault();
        if (dlgPalette.open) closePalette();
        else openPalette();
      } else if (mod && e.key.toLowerCase() === 't') {
        e.preventDefault();
        createTab('start', 'Nueva pestaña', 'artery://newtab', 'artery');
      } else if (mod && e.key.toLowerCase() === 'b') {
        e.preventDefault();
        toggleSidebar();
      } else if (mod && e.key.toLowerCase() === 'l') {
        e.preventDefault();
        omniboxInput?.focus();
        omniboxInput?.select();
      } else if (e.key === 'F5' || (mod && e.key.toLowerCase() === 'r')) {
        e.preventDefault();
        triggerReload();
      } else if (e.altKey && e.key === 'Home') {
        e.preventDefault();
        triggerHome();
      }
    });

    window.addEventListener('resize', () => {
      syncWorkspacePill();
      syncTabIndicator();
      if (dlgSettings.open) syncPerfPill();
    });

    renderAll();

    // Subtle entrance hint after initial mount
    setTimeout(() => {
      syncWorkspacePill();
      syncTabIndicator();
    }, 60);
  }

  window.ArteryLab = {
    init: initArteryLab,
    ICONS,
    LOGOS,
    RELEASES,
    THEMES,
    QUICK_LINKS,
    escapeHtml
  };
})();
