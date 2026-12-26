# Benchmarks Imparciales 3-Vías: Artery v0.7.0 (CEF Minimal vs WebView2) vs. Chrome

Mediciones reproducibles ejecutadas en Windows con `benchmarks/run-benchmarks.ps1`.

- **Fecha:** 2026-12-25 22:48
- **SO:** Microsoft Windows 11 Pro (10.0.26300)
- **CPU / Hilos lógicos / RAM:** AMD Ryzen 5 5500 / 12 hilos / 31.9 GB RAM
- **Repeticiones:** 2 por escenario (mediana) · Ventana de observación: 14s
- **App base Artery (sin motor):** `7.6 MB` (`artery.exe` + `assets/` + `scripts/` + loader)
- **Runtime WebView2 autocontenido (`dist/runtime/`):** `703.75 MB` (total: `711.35 MB`)
- **Runtime CEF Minimal (`dist/cef/`):** `367.02 MB` (total: `374.62 MB`)
- **Google Chrome en disco:** `531.82 MB` (159.0.8154.113)
- **Microsoft Edge:** No instalado en este host

## StartPage (0 pestañas)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (CEF Minimal) | 374.62 | 547 | 83.7 | 79.89 | 968.75 | 0.58% | 136 / 0.28 MB | 0 / 0 MB | 1 / 12 |
| Artery (WebView2) | 711.35 | 572.5 | 83.82 | 80.1 | 960.95 | 0.57% | 136 / 0.28 MB | 0 / 0 MB | 1 / 12 |
| Google Chrome (159.0.8154.113) | 531.82 | 373 | 580.76 | 277.36 | 4937.5 | 2.93% | 26871.5 / 41.43 MB | 11438.5 / 29.76 MB | 11 / 218 |

## 1 pestaña (example.com)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (CEF Minimal) | 374.62 | 559.5 | 326.29 | 174.13 | 2515.65 | 1.5% | 1719.5 / 12.18 MB | 1751.5 / 0.61 MB | 6 / 143.5 |
| Artery (WebView2) | 711.35 | 549 | 387.18 | 213.88 | 2070.35 | 1.23% | 1618 / 5 MB | 1612 / 0.7 MB | 7.5 / 156 |
| Google Chrome (159.0.8154.113) | 531.82 | 287 | 589.24 | 281.92 | 4953.1 | 2.95% | 27024 / 41.53 MB | 11534 / 28.35 MB | 11 / 221.5 |

## 5 pestañas (realistas)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (CEF Minimal) | 374.62 | 588.5 | 660.08 | 399.28 | 7570.3 | 4.51% | 17848.5 / 69.94 MB | 19370 / 52.64 MB | 7 / 188 |
| Artery (WebView2) | 711.35 | 541.5 | 662.08 | 426.42 | 4539.05 | 2.7% | 12565 / 21.63 MB | 15887 / 15.2 MB | 9.5 / 207 |
| Google Chrome (159.0.8154.113) | 531.82 | 320 | 1083.35 | 625.91 | 10515.65 | 6.26% | 36075 / 51 MB | 24048.5 / 42.4 MB | 16.5 / 301 |

## 10 pestañas (estrés multi-tab)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (CEF Minimal) | 374.62 | 556 | 496.58 | 239.72 | 4210.9 | 2.5% | 5501 / 21.18 MB | 6411.5 / 6.72 MB | 7 / 174 |
| Artery (WebView2) | 711.35 | 567 | 532.92 | 329.24 | 3718.75 | 2.21% | 7675 / 11.65 MB | 8558 / 5.37 MB | 9.5 / 190.5 |
| Google Chrome (159.0.8154.113) | 531.82 | 375 | 1431.37 | 787.63 | 13085.95 | 7.79% | 42771.5 / 53.56 MB | 33631 / 49.08 MB | 21.5 / 382 |

## Metodología

- **Comparación justa (apples-to-apples):** cada navegador arranca con perfil limpio (`--fresh` / `--user-data-dir` temporal), mide **1.ª Ventana** hasta `MainWindowHandle != 0`, espera **14s** (suficiente para activar la **Hibernación Fase 2 a `0 MB`** de Artery en segundo plano) y suma `WorkingSetSize`, `PrivatePageCount`, `CPU`, **I/O de almacenamiento** e **hilos** de todo el árbol de procesos.
- **Disco (MB):** cuenta el paquete **100% autocontenido** de cada motor (`dist/runtime/` o `dist/cef/`) frente al directorio de instalación de Chrome.

## Cómo reproducir

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -ArteryMode webview2 -Runs 2 -ObserveSeconds 15
powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -ArteryMode both -Runs 2 -ObserveSeconds 15
```
