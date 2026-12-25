# Benchmarks Imparciales 3-Vías: Artery v0.5.0 (CEF Minimal vs WebView2) vs. Chrome

Mediciones reproducibles ejecutadas en Windows con `benchmarks/run-benchmarks.ps1`.

- **Fecha:** 2026-12-25 18:45
- **SO:** Microsoft Windows 11 Pro (10.0.26300)
- **CPU / Hilos lógicos / RAM:** AMD Ryzen 5 5500 / 12 hilos / 31.9 GB RAM
- **Repeticiones:** 2 por escenario (mediana) · Ventana de observación: 14s
- **App base Artery (sin motor):** `6.99 MB` (`artery.exe` + `assets/` + `scripts/` + loader)
- **Runtime WebView2 autocontenido (`dist/runtime/`):** `703.75 MB` (total: `710.74 MB`)
- **Runtime CEF Minimal (`dist/cef/`):** `367.02 MB` (total: `374.01 MB`)
- **Google Chrome en disco:** `531.82 MB` (159.0.8154.113)
- **Microsoft Edge:** No instalado en este host

## StartPage (0 pestañas)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (CEF Minimal) | 374.01 | 659.5 | 86.7 | 80.96 | 218.75 | 0.13% | 39 / 0.17 MB | 0 / 0 MB | 1 / 12 |
| Artery (WebView2) | 710.74 | 576.5 | 84.68 | 80.92 | 273.4 | 0.16% | 39 / 0.17 MB | 0 / 0 MB | 1 / 12 |
| Google Chrome (159.0.8154.113) | 531.82 | 292 | 591.47 | 311.48 | 4515.65 | 2.68% | 26164.5 / 41.28 MB | 10283 / 23.47 MB | 12 / 216.5 |

## 1 pestaña (example.com)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (CEF Minimal) | 374.01 | 568 | 180.8 | 172.6 | 1960.95 | 1.16% | 1784 / 10.5 MB | 1997 / 0.68 MB | 6 / 143 |
| Artery (WebView2) | 710.74 | 605 | 398.01 | 228.14 | 1554.7 | 0.92% | 2420 / 8.6 MB | 1550.5 / 0.68 MB | 8 / 161.5 |
| Google Chrome (159.0.8154.113) | 531.82 | 303.5 | 608.02 | 333.44 | 4742.15 | 2.82% | 26758 / 41.44 MB | 11037.5 / 25.68 MB | 11 / 219 |

## 5 pestañas (realistas)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (CEF Minimal) | 374.01 | 573.5 | 303.47 | 283.03 | 5367.2 | 3.2% | 11559 / 33.36 MB | 15439.5 / 18.42 MB | 5 / 143 |
| Artery (WebView2) | 710.74 | 572.5 | 543.74 | 383.52 | 3375 | 2.01% | 12055.5 / 21.6 MB | 14345 / 12.48 MB | 7 / 165.5 |
| Google Chrome (159.0.8154.113) | 531.82 | 337 | 1095.97 | 661 | 9710.95 | 5.78% | 35773.5 / 50.04 MB | 23697.5 / 40.18 MB | 16 / 299.5 |

## 10 pestañas (estrés multi-tab)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | CPU % | Read Ops / MB | Write Ops / MB | Procs / Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (CEF Minimal) | 374.01 | 571 | 276.12 | 205.4 | 4023.45 | 2.4% | 6577.5 / 23 MB | 7928.5 / 10.16 MB | 5 / 132.5 |
| Artery (WebView2) | 710.74 | 562 | 449.96 | 476.52 | 2765.65 | 1.64% | 7825.5 / 13.07 MB | 7758.5 / 4.18 MB | 7.5 / 161.5 |
| Google Chrome (159.0.8154.113) | 531.82 | 381.5 | 1428.4 | 806.36 | 11593.75 | 6.9% | 44368.5 / 55.18 MB | 33907.5 / 50.12 MB | 21 / 373 |

## Metodología

- **Comparación justa (apples-to-apples):** cada navegador arranca con perfil limpio (`--fresh` / `--user-data-dir` temporal), mide **1.ª Ventana** hasta `MainWindowHandle != 0`, espera **14s** (suficiente para activar la **Hibernación Fase 2 a `0 MB`** de Artery en segundo plano) y suma `WorkingSetSize`, `PrivatePageCount`, `CPU`, **I/O de almacenamiento** e **hilos** de todo el árbol de procesos.
- **Disco (MB):** cuenta el paquete **100% autocontenido** de cada motor (`dist/runtime/` o `dist/cef/`) frente al directorio de instalación de Chrome.

## Cómo reproducir

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -ArteryMode webview2 -Runs 2 -ObserveSeconds 15
powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -ArteryMode both -Runs 2 -ObserveSeconds 15
```
