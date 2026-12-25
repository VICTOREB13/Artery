# Plantilla Base Agentes VE-CORE v2 — SDD + TDD + ODD & Walk en Vivo

Plantilla arquitectónica y entorno operativo determinista para desarrollo asistido por agentes en **Orca** con workers **OpenCode** (`opencode/deepseek-v4.1-flash-free`).

---

## 🚀 Cómo Iniciar un Proyecto Nuevo (Prompt Maestro de Inicio)

Abre el workspace en **Orca** y envía este **Prompt Maestro** al chat del **Orquestador (Neon / Carbon)**:

```markdown
Hola Orquestador. Vamos a iniciar un nuevo proyecto a partir de esta plantilla base VE-CORE v2.

NOMBRE DEL PROYECTO: [Nombre del Proyecto]
VISIÓN Y OBJETIVO DE NEGOCIO: [Qué hace el producto, público objetivo y propuesta de valor]
ALCANCE MVP (ITERACIÓN v0.1.0): [2-4 funcionalidades nucleares del primer release]
STACK PACK: [stack-go | stack-rust | stack-enterprise | stack-mobile]

Ejecuta el protocolo de arranque VE-CORE v2 (Living Docs orgánicos):
1. Actualiza los Living Docs base en `artifacts/` (Markdown estándar, enlaces relativos y Mermaid permitido):
   - `artifacts/project_overview.md`: visión de negocio, alcance MVP v0.1.0 e índice con enlaces relativos.
   - `artifacts/architecture/architecture.md`: declara `stack_pack`, topología, fronteras de módulos y ADRs clave.
   - `artifacts/CHANGELOG.md`: inicializa `## [Unreleased]` para trazabilidad histórica (actualizado al cerrar releases).
2. Crea los Living Docs condicionales **solo si el proyecto los necesita**:
   - `artifacts/architecture/api_spec.md`: únicamente si el MVP expone endpoints HTTP/RPC (particionable en `artifacts/architecture/api/<dominio>.md` cuando supera ~10–15 endpoints).
   - `artifacts/architecture/design_system.md`: únicamente si el MVP tiene interfaz UI.
3. Crea el milestone y los issues iniciales con GitHub CLI (`gh api repos/{owner}/{repo}/milestones -f title=<nombre>` y `gh issue create --milestone <nombre>`) usando `.github/ISSUE_TEMPLATE/slice.yml` y declarando `risk:tier-0|1|2` (tareas, planes, Walk y releases viven en GitHub, no en git).
4. Si el STACK PACK es `stack-go`, `stack-rust` o `stack-mobile`, elimina `src/features/resource/` (y las dependencias `hono`/`zod` si no aplican); en repos de equipo actualiza `.github/CODEOWNERS` con los usuarios u organización reales.
5. No escribas código de producción en este chat raíz. Despacha workers aislados con:
   `orca worktree create --name <dominio>` + `orca orchestration worker-start --worktree name:<dominio> --agent opencode --model opencode/deepseek-v4.1-flash-free`
   y espera la notificación del sistema (no hagas polling).
```

> 📖 **Guía de Arquitectura:** Consulta [.agents/documentation/DOC_Arquitectura_Agentes.md](.agents/documentation/DOC_Arquitectura_Agentes.md).

---

## 📦 Portabilidad e Instalación Multi-Dispositivo

### 1. Archivos que DEBES Copiar
- `.agents/` (skills, scripts, documentación, `bunfig.toml` y `tsconfig.json`).
- `.github/` (`CODEOWNERS`, `PULL_REQUEST_TEMPLATE.md`, `ISSUE_TEMPLATE/slice.yml` y workflows).
- `artifacts/` (Living Docs orgánicos: `project_overview.md`, `CHANGELOG.md` y `architecture/`).
- `src/` (código base y slice de ejemplo).
- `package.json`, `bun.lock`, `bunfig.toml`, `.gitignore`, `.gitattributes`, `AGENTS.md`, `README.md`.

### 2. Archivos que NO DEBES Copiar
- `node_modules/`, `vendor/`, `.venv/`, `.dart_tool/` (se regeneran con `bun install` o el gestor nativo).
- `_workspace/` (estado efímero local).

---

## 🏛️ Metodología VE-CORE v2 (SDD + TDD + ODD)

1. **SDD Orgánico:** En proyectos con API HTTP/RPC, contratos en `api_spec.md` (o `api/<dominio>.md` en modo particionado) y paridad auditada con `bun run lint:contracts`. Sin API, SDD se omite orgánicamente.
2. **TDD Co-localizado:** Suites `[slice].test.ts` (o `_test.dart`) en `src/features/[slice]/` (<500ms).
3. **ODD & Pirámide de 3 Niveles:** N1 Unit/SDD → N2 Smoke Headless → N3 Auditoría `playwright` MCP (DOM `<800` óptimo, `800–1399` advertencia, `≥1400` fatal).
4. **Walk en Vivo (`verify`):** flujo obligatorio `Construir -> Walk en vivo [PASS | FAIL | NOT WALKABLE] -> PR -> Checks -> Merge`. En `risk:tier-1` y `risk:tier-2`, un worker independiente (`W2 Live-Walker`) ejecuta el recorrido; el builder no se auto-aprueba. `needs-human` escala al coordinador.
5. **Roles Orca:** `W1 Builder` implementa, `W2 Live-Walker` verifica el flujo real, `W3 Risk Reviewer & Release Scribe` audita el riesgo del diff y redacta notas/artefactos.

---

## 📂 Estructura del Repositorio

- `artifacts/`: Living Docs orgánicos en Markdown estándar (`project_overview.md`, `CHANGELOG.md`, `architecture/architecture.md`, y opcionales `api_spec.md` / `api/<dominio>.md` / `design_system.md`). Deltas (`Issues`, `Milestones`, `PRs`, `Releases`) viven en GitHub.
- `.agents/`: `bunfig.toml`, `tsconfig.json`, `scripts/`, `skills/` (capacidades y Stack Packs) y `documentation/`.
- `.github/`: `CODEOWNERS`, plantilla de PR, Issue Form de slice y `workflows/harness-ci.yml`.
- `src/`: código fuente bajo Vertical Slice Architecture (`src/features/resource/`).
- `AGENTS.md`: protocolo operativo maestro ([AGENTS.md](AGENTS.md)).

---

## 🚦 Comandos de Verificación

```sh
bun install --frozen-lockfile
bun run check        # tipos y sintaxis (.agents/tsconfig.json)
bun run lint         # linting estático nativo (.agents/ y src/)
bun run fmt:check    # verificación de formato nativo
bun run validate     # lint:contracts + test:artifacts + score:skills + test:audit
bun run test         # suites de .agents/ y src/
bun run check:all    # check + lint + fmt:check + validate + test
bun run .agents/scripts/validate_existing_artifacts.ts --changed --base origin/main
```

En Windows, el agente prefiere el MCP `fastsh` sobre PowerShell cuando está disponible.

Para dependencias y frameworks externos, consulta siempre la documentación y versión vigente vía MCP `context7` (`AGENTS.md §10`; prohibido fijar versiones en docs o skills).

---

## 🔐 Infraestructura Nativa de GitHub

- **CODEOWNERS:** revisión obligatoria de `/.github/`, `/AGENTS.md`, `/.agents/scripts/` y `/.agents/skills/`.
- **Issue Form:** `.github/ISSUE_TEMPLATE/slice.yml` con tier de riesgo, contratos SDD y criterios del Walk en vivo.
- **PR Template:** issue vinculado, milestone, `risk:tier-*`, veredicto y evidencia del Walk, checklist de `bun run check:all`.
- **CI endurecido:** `.github/workflows/harness-ci.yml` con `permissions: contents: read`, `concurrency`, `fetch-depth: 1`, `persist-credentials: false` y `bun run check:all` (validación completa de Living Docs); `--changed --base <ref>` queda como comando local opcional.
