# Benchmarks Imparciales 3-Vías: Artery v0.6.0 (CEF Minimal vs WebView2) vs. Chrome

Mediciones reproducibles ejecutadas en Windows con `benchmarks/run-benchmarks.ps1`.

- **Fecha:** 2026-12-25 19:39
- **SO:** Microsoft Windows 11 Pro (10.0.26300)
- **CPU / Hilos lógicos / RAM:** AMD Ryzen 5 5500 / 12 hilos / 31.9 GB RAM
- **Repeticiones:** 2 por escenario (mediana) · Ventana de observación: 14s
- **App base Artery (sin motor):** `7.23 MB` (`artery.exe` + `assets/` + `scripts/` + loader)
- **Runtime WebView2 autocontenido (`dist/runtime/`):** `703.75 MB` (total: `710.98 MB`)
- **Runtime CEF Minimal (`dist/cef/`):** `367.02 MB` (total: `374.25 MB`)
- **Google Chrome en disco:** `531.82 MB` (159.0.8154.113)
- **Microsoft Edge:** No instalado en este host

## StartPage (0 pestañas)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (CEF Minimal) | 374.25 | 586 | 85.52 | 79.98 | 273.45 | 0.16% | 120 / 0.19 MB | 0 / 0 MB | 1 / 12 |
| Artery (WebView2) | 710.98 | 643 | 83.68 | 80.1 | 281.25 | 0.17% | 120 / 0.19 MB | 0 / 0 MB | 1 / 12 |
| Google Chrome (159.0.8154.113) | 531.82 | 315 | 582.12 | 305.38 | 4664.1 | 2.78% | 27011.5 / 41.46 MB | 11549 / 27.28 MB | 11 / 217 |

## 1 pestaña (example.com)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (CEF Minimal) | 374.25 | 571 | 342.76 | 176.83 | 2085.95 | 1.24% | 1913 / 11.71 MB | 1978.5 / 0.64 MB | 6 / 146 |
| Artery (WebView2) | 710.98 | 551 | 389.3 | 228.76 | 1593.75 | 0.95% | 2541.5 / 8.71 MB | 1581 / 0.68 MB | 7.5 / 155.5 |
| Google Chrome (159.0.8154.113) | 531.82 | 303.5 | 602.66 | 332.74 | 4921.85 | 2.93% | 26652.5 / 41.22 MB | 11048 / 26.66 MB | 11 / 219 |

## 5 pestañas (realistas)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (CEF Minimal) | 374.25 | 578.5 | 501.87 | 312.75 | 4585.9 | 2.73% | 11008 / 38.44 MB | 13220 / 12.5 MB | 5 / 148 |
| Artery (WebView2) | 710.98 | 572.5 | 544 | 384.28 | 3718.75 | 2.22% | 12402 / 22.1 MB | 14562 / 13.6 MB | 7 / 169.5 |
| Google Chrome (159.0.8154.113) | 531.82 | 335 | 1095.92 | 662.77 | 9460.95 | 5.64% | 35804 / 49.82 MB | 24335.5 / 43.16 MB | 16 / 301 |

## 10 pestañas (estrés multi-tab)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (CEF Minimal) | 374.25 | 595.5 | 443.26 | 199.75 | 3515.6 | 2.09% | 5794 / 22.94 MB | 6439.5 / 9.34 MB | 5 / 133.5 |
| Artery (WebView2) | 710.98 | 570 | 444.08 | 476.78 | 2906.25 | 1.73% | 8131 / 13.34 MB | 8059 / 4.32 MB | 7 / 156.5 |
| Google Chrome (159.0.8154.113) | 531.82 | 386 | 1450.7 | 814.54 | 11609.4 | 6.91% | 45659 / 56.72 MB | 34762.5 / 54.74 MB | 22 / 380 |

## Metodología

- **Comparación justa (apples-to-apples):** cada navegador arranca con perfil limpio (`--fresh` / `--user-data-dir` temporal), mide **1.ª Ventana** hasta `MainWindowHandle != 0`, espera **14s** (suficiente para activar la **Hibernación Fase 2 a `0 MB`** de Artery en segundo plano) y suma `WorkingSetSize`, `PrivatePageCount`, `CPU`, **I/O de almacenamiento** e **hilos** de todo el árbol de procesos.
- **Disco (MB):** cuenta el paquete **100% autocontenido** de cada motor (`dist/runtime/` o `dist/cef/`) frente al directorio de instalación de Chrome.

## Cómo reproducir

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -ArteryMode webview2 -Runs 2 -ObserveSeconds 15
powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -ArteryMode both -Runs 2 -ObserveSeconds 15
```
