# Benchmarks Imparciales: Artery v0.3.2 (Autocontenido) vs. Chrome vs. Edge

Mediciones reproducibles ejecutadas en Windows con `benchmarks/run-benchmarks.ps1`.

- **Fecha:** 2026-12-25 17:34
- **SO:** Microsoft Windows 11 Pro (10.0.26300)
- **CPU / Hilos lógicos / RAM:** AMD Ryzen 5 5500 / 12 hilos / 31.9 GB RAM
- **Repeticiones:** 3 por escenario (mediana) · Ventana de observación: 10s
- **Artery en disco (autocontenido):** **763.55 MB** (app propia `10.56 MB` + `dist/runtime/` Chromium adelgazado `752.99 MB`)
- **Google Chrome en disco:** **531.82 MB** (159.0.8154.113)
- **Microsoft Edge:** No instalado en este host

## Escenario: StartPage / Reposo

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU Total (ms) | CPU % prom. | Read Ops | Read (MB) | Write Ops | Write (MB) | Procesos | Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (v0.3.2) | 763.55 | 592 | 81 | 74.54 | 218.8 | 0.18% | 36 | 0.17 | 0 | 0 | 1 | 12 |
| Google Chrome (159.0.8154.113) | 531.82 | 320 | 566.84 | 296.81 | 4109.4 | 3.42% | 4319 | 6.59 | 6802 | 7.04 | 11 | 217 |

## Escenario: Navegación Web (https://example.com)

| Navegador | Disco (MB) | 1.ª Ventana (ms) | RAM WS (MB) | RAM Priv (MB) | CPU Total (ms) | CPU % prom. | Read Ops | Read (MB) | Write Ops | Write (MB) | Procesos | Hilos |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Artery (v0.3.2) | 763.55 | 544 | 389.98 | 227.4 | 1343.8 | 1.12% | 1958 | 6.5 | 1561 | 0.58 | 8 | 160 |
| Google Chrome (159.0.8154.113) | 531.82 | 284 | 582.39 | 319.32 | 4031.2 | 3.36% | 4693 | 6.98 | 7356 | 7.71 | 11 | 219 |

## Desglose por proceso (última muestra — Navegación Web)

### Artery (v0.3.2)

| Proceso | Rol | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | Read (MB) | Hilos |
| :--- | :--- | ---: | ---: | ---: | ---: | ---: |
| artery.exe | Host GPU (Blood) | 85.27 | 76.1 | 265.6 | 0.32 | 14 |
| msedgewebview2.exe | Browser Main | 99.42 | 26.92 | 625 | 2.58 | 43 |
| msedgewebview2.exe | crashpad-handler | 9.66 | 2.64 | 31.2 | 0 | 11 |
| msedgewebview2.exe | gpu-process | 70.05 | 78.88 | 171.9 | 2.23 | 31 |
| msedgewebview2.exe | utility (network.mojom.NetworkService) | 40.64 | 11.2 | 109.4 | 1.2 | 26 |
| msedgewebview2.exe | utility (storage.mojom.StorageService) | 19.61 | 7.12 | 46.9 | 0.02 | 11 |
| msedgewebview2.exe | renderer | 53.8 | 20.25 | 93.8 | 0.15 | 16 |

### Google Chrome (159.0.8154.113)

| Proceso | Rol | RAM WS (MB) | RAM Priv (MB) | CPU (ms) | Read (MB) | Hilos |
| :--- | :--- | ---: | ---: | ---: | ---: | ---: |
| chrome.exe | Browser Main | 148.62 | 47.57 | 2234.4 | 4.4 | 53 |
| chrome.exe | crashpad-handler | 10.43 | 2.68 | 46.9 | 0 | 11 |
| chrome.exe | gpu-process | 85.77 | 117.65 | 921.9 | 0.52 | 31 |
| chrome.exe | utility (network.mojom.NetworkService) | 38.93 | 13.05 | 156.2 | 1.26 | 27 |
| chrome.exe | utility (storage.mojom.StorageService) | 17.58 | 7.57 | 15.6 | 0.02 | 11 |
| chrome.exe | renderer | 80.42 | 40.04 | 218.8 | 0.47 | 18 |
| chrome.exe | renderer | 54.41 | 18.68 | 93.8 | 0.11 | 14 |
| chrome.exe | renderer | 37.88 | 18.92 | 46.9 | 0.05 | 13 |
| chrome.exe | renderer | 37.7 | 18.7 | 78.1 | 0.05 | 13 |
| chrome.exe | renderer | 40.09 | 19.47 | 62.5 | 0.05 | 14 |
| chrome.exe | renderer | 29.37 | 14.2 | 31.2 | 0.04 | 12 |

## Evolución Artery v0.3.1 → v0.3.2 (Navegación Web `https://example.com`)

| Métrica | v0.3.1 (sistema) | v0.3.2 (autocontenido + Eco) | Delta |
| :--- | ---: | ---: | ---: |
| RAM Working Set (MB) | 429.29 | 389.98 | -39.31 MB |
| RAM Private Commit (MB) | 264.09 | 227.4 | -36.69 MB |
| Procesos | 8 | 8 | 0 |
| Disco total (MB) | 10.55 *(sin runtime)* | 763.55 *(con runtime)* | Independiente |

## Metodología

- **Comparación justa (apples-to-apples):**
  - **1.ª Ventana (ms):** tiempo desde `Start-Process` hasta `MainWindowHandle != 0` idéntico para todos los navegadores.
  - **Disco (MB):** Artery incluye **todo** `dist/` con su propio Chromium autocontenido `dist/runtime/` (adelgazado sin bloat de Edge ni 164 locales extra).
  - **CPU Total (ms):** suma de `KernelModeTime + UserModeTime` de todo el árbol de procesos tras 10s; **CPU % prom.** normalizado por `12` hilos lógicos.
  - **I/O de almacenamiento:** contadores nativos `Win32_Process` (`ReadOperationCount`, `ReadTransferCount`, `WriteOperationCount`, `WriteTransferCount`) sumados en todo el árbol.

## Cómo reproducir

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\bundle-runtime.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -Runs 3 -Url "https://example.com" -ObserveSeconds 10
```
