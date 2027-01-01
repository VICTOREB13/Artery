# Third-Party Notices

Artery is licensed under the [MIT License](LICENSE). It builds on and integrates the following third-party software and assets:

## 1. Blood Programming Language & Standard Packages
- **Project:** [anomalyco/blood](https://github.com/anomalyco/blood) (`v0.0.30`)
- **Components used:** Compiler toolchain, `pkg/ui`, `pkg/ui.app`, `pkg/ui.tokens`, `pkg/bsqlite`, `pkg/sql`, and `pkg/svg`.
- **Notes:** Blood is early pre-alpha software. Artery follows its own license boundaries and does not modify or vendor the Blood compiler.

## 2. Chromium Embedded Framework (CEF) & Chromium
- **Project:** [Chromium Embedded Framework](https://bitbucket.org/chromiumembedded/cef) (Spotify Automated Builds minimal distribution) and [Chromium](https://www.chromium.org/)
- **License:** BSD 3-Clause License (CEF and Chromium; bundled components inside the downloaded runtime retain their own licenses).
- **Distribution:** Prebuilt binaries are **not** committed to this repository. They are fetched on demand with SHA-1 verification via `scripts/fetch-cef.ps1`.
- **Headers:** C API headers under `packages/adapters/cef_win/c/include/` retain their original BSD copyright notices.

## 3. Microsoft Edge WebView2 SDK
- **Project:** [Microsoft Edge WebView2](https://developer.microsoft.com/en-us/microsoft-edge/webview2/)
- **Headers:** Vendored COM headers under `packages/adapters/webview2_win/c/include/` (`WebView2.h`, `WebView2EnvironmentOptions.h`) retain their original Microsoft copyright and license notices.
- **Distribution:** The optional standalone WebView2 runtime (`dist/runtime/`) is **not** committed to this repository; it is packaged locally via `scripts/bundle-runtime.ps1`.

## 4. Allo Font Family
- **License:** SIL Open Font License 1.1 (`SIL OFL 1.1`)
- **Usage:** Static font faces bundled under `assets/fonts/` (`Allo-Regular.otf`, `Allo-Medium.otf`, `Allo-Bold.otf`, `Allo-Oblique.otf`) for Artery's native DirectWrite GPU chrome.

## 5. Vector Iconography
- **Location:** `assets/icons/*.svg` (20 minimal stroke icons, 24×24 viewBox)
- **Style & License:** Minimalist Lucide-inspired vector stroke iconography under MIT-compatible terms, tinted and rasterized locally at startup via Blood's `pkg/svg`.

## 6. Tracker Blocklist
- **Location:** `assets/blocklist/trackers.txt` (`3,571` unique sorted lowercase domains)
- **Usage:** Compiled into an in-memory sorted table for `O(log N)` binary-search request blocking inside both browser adapters, with a per-site allowlist controlled by the user.

## 7. Brand Assets
- **Location:** `assets/brand/` and `docs/brand/`
- **Owner:** Victor Engineer (personal brand marks; **not** covered by the MIT grant for re-branding third-party forks without permission).
