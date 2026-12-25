# Benchmarks de Artery vs. Chrome vs. Edge

Mediciones reproducibles ejecutadas en Windows con `benchmarks/run-benchmarks.ps1`.

- **Fecha:** 2026-12-25 17:08
- **SO:** Microsoft Windows 11 Pro (10.0.26300)
- **CPU / RAM:** AMD Ryzen 5 5500                                / 31.9 GB RAM
- **URL de prueba:** `https://example.com`
- **Repeticiones por navegador:** 3 (se reporta la mediana; espera de estabilización RAM: 4s)

| Navegador | Versión | Estado | Disco (MB) | Cold Start (ms) | RAM Working Set (MB) | Notas |
| :--- | :--- | :--- | ---: | ---: | ---: | :--- |
| Artery | v0.3.1 | Medido | 10.55 | 6969 | 432.17 | Incluye motor bsqlite embebido y assets Allo/VE; reutiliza WebView2 Runtime del SO. |
| Google Chrome | 159.0.8154.113 | Medido | 531.82 | 301 | 591.38 | Perfil temporal limpio, sin extensiones; cold start hasta primera ventana visible. |
| Microsoft Edge | — | No instalado | — | — | — | No se encontró msedge.exe en rutas estándar. |

## Muestras brutas

- **Artery:** Cold Start ms = `[1208, 6980, 6969]` · RAM MB = `[122.51, 432.17, 432.81]`
- **Google Chrome:** Cold Start ms = `[301, 312, 301]` · RAM MB = `[591.38, 591.4, 586.73]`

## Metodología

- **Disco (MB):** tamaño total de `dist/` para Artery y del directorio de instalación del binario para Chrome/Edge. *Nota honesta:* Artery reutiliza **Microsoft Edge WebView2 Runtime** instalado en el sistema operativo, por lo que su huella propia no incluye los binarios compartidos de Chromium.
- **Cold Start (ms):**
  - En **Artery**, tiempo total de `artery.exe --smoke-test https://example.com` hasta carga completa (`load_finished` + cierre limpio).
  - En **Chrome/Edge**, tiempo hasta aparición de la primera ventana principal (`MainWindowHandle != 0`) con perfil limpio temporal; suele ser menor que `load_finished` completo, por lo que la comparación favorece ligeramente a Chrome/Edge.
- **RAM Working Set (MB):** suma de `WorkingSetSize` de todo el árbol de procesos descendiente tras 4s con `https://example.com` abierta.

## Cómo reproducir

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File benchmarks\run-benchmarks.ps1 -Runs 3 -Url "https://example.com"
```
