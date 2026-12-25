# Benchmarks Imparciales: Artery v0.4.0 (Camino B) vs. Chrome

Mediciones reproducibles ejecutadas en Windows con `benchmarks/run-benchmarks.ps1`.

- **Fecha:** 2026-12-25 18:21
- **SO:** Microsoft Windows 11 Pro (10.0.26300)
- **CPU / Hilos lógicos / RAM:** AMD Ryzen 5 5500 / 12 hilos / 31.9 GB RAM
- **Repeticiones:** 2 por escenario (mediana) · Ventana de observación: 14s
- **App base Artery (sin motor):** `6.76 MB` (`artery.exe` + `assets/` + `scripts/` + loader)
- **Runtime WebView2 autocontenido (`dist/runtime/`):** `703.75 MB` (total: `710.51 MB`)
- **Google Chrome en disco:** `531.82 MB` (159.0.8154.113)
- **Microsoft Edge:** No instalado en este host

## StartPage (0 pestañas)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (WebView2) | 710.51 | 595.5 | 80.62 | 74.53 | 304.7 | 0.18% | 36 / 0.17 MB | 0 / 0 MB | 1 / 12 |
| Google Chrome (159.0.8154.113) | 531.82 | 324.5 | 586.08 | 310.15 | 4546.85 | 2.7% | 26250 / 41.26 MB | 10416 / 22.68 MB | 11 / 218 |

## 1 pestaña (example.com)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (WebView2) | 710.51 | 550 | 390.47 | 222.62 | 1398.4 | 0.84% | 2368 / 8.27 MB | 1579 / 0.68 MB | 8 / 161.5 |
| Google Chrome (159.0.8154.113) | 531.82 | 318 | 634.74 | 345.46 | 5093.75 | 3.03% | 29698.5 / 45.17 MB | 11891 / 32.46 MB | 12 / 238 |

## 5 pestañas (realistas)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (WebView2) | 710.51 | 554.5 | 529.11 | 402.21 | 3554.7 | 2.12% | 11925.5 / 21.28 MB | 14294 / 12.4 MB | 7.5 / 170.5 |
| Google Chrome (159.0.8154.113) | 531.82 | 337.5 | 1113.47 | 665.47 | 9812.5 | 5.84% | 38711 / 53.48 MB | 24914 / 47.18 MB | 17 / 313 |

## 10 pestañas (estrés multi-tab)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (WebView2) | 710.51 | 569 | 458.16 | 468.96 | 2742.2 | 1.63% | 7780.5 / 12.71 MB | 7749 / 4.22 MB | 8 / 166.5 |
| Google Chrome (159.0.8154.113) | 531.82 | 383.5 | 1452.24 | 816.27 | 11578.1 | 6.9% | 44379 / 55.27 MB | 33131.5 / 48.3 MB | 22 / 386 |

## Metodología

- **Comparación justa (apples-to-apples):** cada navegador arranca con perfil limpio (`--fresh` / `--user-data-dir` temporal), mide **1.ª Ventana** hasta `MainWindowHandle != 0`, espera **14s** (suficiente para activar la **Hibernación Fase 2 a `0 MB`** de Artery en segundo plano) y suma `WorkingSetSize`, `PrivatePageCount`, `CPU`, **I/O de almacenamiento** e **hilos** de todo el árbol de procesos.
- **Disco (MB):** cuenta el paquete **100% autocontenido** de cada motor (`dist/runtime/` o `dist/cef/`) frente al directorio de instalación de Chrome.

## Cómo reproducir

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -ArteryMode webview2 -Runs 2 -ObserveSeconds 15
powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -ArteryMode both -Runs 2 -ObserveSeconds 15
```
