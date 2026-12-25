---
name: stack-blood
description: >-
  Stack Pack VE-CORE v2 for Blood (anomalyco/blood) native Windows/desktop projects.
  Maps Modular Monolith (workspace.blood + caps), Vertical Slice Architecture (packages/features/<slice>/),
  Micro-MVC (<300 LoC), Hexagonal Architecture (service/layer/provide), TDD (blood test),
  and strict FFI isolation (ffi + allow_ffi + grants).
permissions:
  browser: false
  terminal: true
  file_system: read_write
---

# Stack Pack: Blood (VE-CORE v2)

Convenciones obligatorias para proyectos **Blood** (`x86_64-pc-windows-msvc`, Linux, macOS, Wasm) bajo **VE-CORE v2**.

## 1. Mapeo Arquitectónico Nativo

| Pilar VE-CORE | Primitiva Blood | Garantía |
| :--- | :--- | :--- |
| **Monolito Modular** | `workspace.blood` + `package.blood` con `caps: [...]` | Los paquetes de dominio declaran `caps: []` y el compilador bloquea acceso directo a SO/red/FFI. |
| **Arquitectura Hexagonal** | `service` (puerto), `layer` (adaptador), `provide` (DI raíz) | El dominio solo declara `needs { Puerto }`; producción y tests intercambian `layer`. |
| **Vertical Slice (VSA)** | `packages/features/<slice>/` | Cero acoplamiento lateral; cada slice declara sus dependencias en `package.blood`. |
| **Micro-MVC (<300 LoC)** | `*_model.blood`, `*_service.blood`, `*_controller.blood`, `*_view.blood`, `*_tests.blood` | Archivos pequeños, cohesivos y verificables de forma aislada. |
| **Frontera FFI Segura** | `packages/adapters/<adaptador>/` | Único paquete con `ffi: .Some(...)`; el composition root concede `allow_ffi: true` explícito. |

## 2. Reglas de Sintaxis Vigentes

- Leer `.agents/skills/blood/SKILL.md` y `.agents/skills/blood/references/language.md` antes de escribir código `.blood`.
- `needs { ... } fails { ... }` siempre después del tipo de retorno `-> R`.
- Variables locales mutables con `let x: T = ...` (sin `let mut`).
- Parámetros prestados por defecto; usar `mut` o `move` en llamada y firma cuando aplique.
- Errores tipados con `fails { E }` y propagación `?` / `try { ... } catch { ... }` / `??`.
- Referenciar APIs nativas o de librerías externas sin fijar versiones obsoletas; consultar `blood guide` y `context7` cuando corresponda.

## 3. Pirámide de Verificación (3 Niveles)

1. **N1 Unit / Contrato (`blood test`):** tests co-localizados en `*_tests.blood` usando `provide { Puerto.Memory }` y property-based testing (`std.Tape`).
2. **N2 Build / Estático (`blood check && blood lint && blood build`):** verificación completa de tipos, capacidades, lints y generación del binario nativo.
3. **N3 Walk en vivo (`verify`):** ejecución real del binario generado, comprobación del flujo principal y salida limpia (`exit 0`).

## 4. Disciplina de Puertos y FFI

- Ningún slice en `packages/features/` declara `ffi` ni llama símbolos C directamente.
- Todo código C23/COM/Win32 vive en `packages/adapters/<adaptador>/c/` con ABI mínima, buffers protegidos (`defer keep(...)` cuando C retiene punteros) y cola de eventos sin reentrancia peligrosa.
- Usar `blood_last_trap_code()` o códigos de error explícitos en fronteras ABI.
- Prohibido el uso de `pkg/tls` o criptografía de Blood en producción mientras no estén auditados.
