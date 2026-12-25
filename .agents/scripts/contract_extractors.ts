import { readFileSync } from "node:fs";
import { extname } from "node:path";
import { normalizePath, toCanonicalKey, type ContractEndpoint } from "./contract_spec";
import { extractEndpointsFromGo, extractEndpointsFromRust } from "./contract_extractors_native";
import { isInsideSpan, maskComments, readBalancedCall, stringSpans } from "./code_scan";

export { extractEndpointsFromGo, extractEndpointsFromRust };
export type SupportedStack = "node" | "flutter" | "laravel" | "python" | "go" | "rust";

export const STACK_EXTENSIONS: Record<SupportedStack, string[]> = {
  node: [".ts", ".tsx", ".js", ".jsx", ".mjs", ".cjs"],
  flutter: [".dart"],
  laravel: [".php"],
  python: [".py"],
  go: [".go"],
  rust: [".rs"],
};

export function stackForFile(filePath: string): SupportedStack | null {
  const ext = extname(filePath).toLowerCase();
  for (const [stack, extensions] of Object.entries(STACK_EXTENSIONS) as [SupportedStack, string[]][]) {
    if (extensions.includes(ext)) return stack;
  }
  return null;
}

const VERBS = "get|post|put|patch|delete|options|head";

function endpointFactory(filePath: string) {
  const endpoints: ContractEndpoint[] = [];
  const seen = new Set<string>();
  return {
    endpoints,
    push(method: string, rawPath: string, line?: number) {
      const canonical = toCanonicalKey(method, rawPath);
      if (seen.has(canonical)) return;
      seen.add(canonical);
      endpoints.push({
        method: method.toUpperCase(),
        path: normalizePath(rawPath),
        canonical,
        raw: `${method.toUpperCase()} ${rawPath}`,
        source: filePath,
        line,
      });
    },
  };
}

function lineAt(content: string, index: number): number {
  return content.slice(0, index).split("\n").length;
}

function skipQuoted(code: string, start: number): number {
  const quote = code[start];
  let i = start + 1;
  while (i < code.length) {
    if (code[i] === "\\") {
      i += 2;
      continue;
    }
    if (code[i] === quote) return i + 1;
    i++;
  }
  return code.length;
}

function callEnd(code: string, openParen: number): number {
  let depth = 1;
  let i = openParen + 1;
  while (i < code.length) {
    const ch = code[i];
    if (ch === '"' || ch === "'" || ch === "`") {
      i = skipQuoted(code, i);
      continue;
    }
    if (ch === "(") depth++;
    else if (ch === ")" && --depth === 0) return i;
    i++;
  }
  return code.length - 1;
}

function firstStringArg(code: string, openParen: number, close: number): string | null {
  let i = openParen + 1;
  while (i < close && /\s/.test(code[i])) i++;
  const quote = code[i];
  if (quote !== '"' && quote !== "'" && quote !== "`") return null;
  const end = skipQuoted(code, i);
  const raw = code.slice(i + 1, end - 1);
  return raw.startsWith("/") ? raw : null;
}

function scanHonoChains(
  code: string,
  spans: ReturnType<typeof stringSpans>,
  push: (m: string, p: string, l: number) => void,
) {
  const isCode = (index: number) => !isInsideSpan(index, spans);
  const honoRegex = /\bnew\s+Hono(?:\s*<[^>]*>)?\s*\(/g;
  let m: RegExpExecArray | null;
  while ((m = honoRegex.exec(code)) !== null) {
    if (!isCode(m.index)) continue;
    let i = callEnd(code, m.index + m[0].length - 1) + 1;
    while (i < code.length) {
      while (i < code.length && /\s/.test(code[i])) i++;
      if (code[i] !== ".") break;
      i++;
      while (i < code.length && /\s/.test(code[i])) i++;
      const ident = code.slice(i).match(/^[A-Za-z_$][A-Za-z0-9_$]*/)?.[0];
      if (!ident) break;
      i += ident.length;
      while (i < code.length && /\s/.test(code[i])) i++;
      if (code[i] !== "(") break;
      const close = callEnd(code, i);
      if (new RegExp(`^(?:${VERBS})$`, "i").test(ident)) {
        const path = firstStringArg(code, i, close);
        if (path) push(ident, path, lineAt(code, i));
      }
      i = close + 1;
    }
  }
}

export function extractEndpointsFromNode(filePath: string, content: string): ContractEndpoint[] {
  const factory = endpointFactory(filePath);
  const code = maskComments(content);
  const spans = stringSpans(code);
  const isCode = (index: number) => !isInsideSpan(index, spans);

  const expressRegex = new RegExp(
    `\\b(?:app|router|route|server|fastify|elysia)\\.(${VERBS})\\s*\\(\\s*["'\`](/[^"'\`]*)["'\`]`,
    "gi",
  );
  let match: RegExpExecArray | null;
  while ((match = expressRegex.exec(code)) !== null) {
    if (!isCode(match.index)) continue;
    factory.push(match[1], match[2], lineAt(code, match.index));
  }

  scanHonoChains(code, spans, (method, path, line) => factory.push(method, path, line));

  const controllerRegex = /@Controller\s*\(\s*(?:["'`]([^"'`]*)["'`])?\s*\)/g;
  const controllers: Array<{ index: number; prefix: string }> = [];
  while ((match = controllerRegex.exec(code)) !== null) {
    if (!isCode(match.index)) continue;
    const raw = match[1] ? match[1].replace(/^\/+|\/+$/g, "") : "";
    controllers.push({ index: match.index, prefix: raw ? `/${raw}` : "" });
  }
  for (let i = 0; i < controllers.length; i++) {
    const regionEnd = i + 1 < controllers.length ? controllers[i + 1].index : code.length;
    const region = code.slice(controllers[i].index, regionEnd);
    const methodRegex = new RegExp(`@(${VERBS})\\s*\\(\\s*(?:["'\`]([^"'\`]*)["'\`])?\\s*\\)`, "gi");
    let n: RegExpExecArray | null;
    while ((n = methodRegex.exec(region)) !== null) {
      if (!isCode(controllers[i].index + n.index)) continue;
      const sub = n[2] ? n[2].replace(/^\/+|\/+$/g, "") : "";
      const fullPath = controllers[i].prefix
        ? `${controllers[i].prefix}/${sub}`.replace(/\/+$/, "") || "/"
        : sub
          ? `/${sub}`
          : "/";
      factory.push(n[1], fullPath, lineAt(code, controllers[i].index + n.index));
    }
  }

  const normalizedPath = filePath.replace(/\\/g, "/");
  if (/(?:^|\/)api\//.test(normalizedPath) && /(?:^|\/)route\.[jt]sx?$/.test(normalizedPath)) {
    const apiPart = normalizedPath.substring(normalizedPath.indexOf("/api/"));
    const routePath = apiPart.replace(/\/route\.[jt]sx?$/, "").replace(/\/\([^)]*\)/g, "");
    const handlers = new Set<string>();
    const exportConst = new RegExp(`export\\s+(?:const|let|var)\\s+(${VERBS})\\b`, "gi");
    const exportFn = new RegExp(`export\\s+(?:async\\s+)?function\\s+(${VERBS})\\b`, "gi");
    const exportList = /export\s*\{([^}]+)\}/g;
    while ((match = exportConst.exec(code)) !== null) {
      if (isCode(match.index)) handlers.add(match[1].toUpperCase());
    }
    while ((match = exportFn.exec(code)) !== null) {
      if (isCode(match.index)) handlers.add(match[1].toUpperCase());
    }
    while ((match = exportList.exec(code)) !== null) {
      if (!isCode(match.index)) continue;
      for (const piece of match[1].split(",")) {
        const name = piece
          .trim()
          .split(/\s+as\s+/i)
          .pop()
          ?.trim()
          .toUpperCase();
        if (name && new RegExp(`^(?:${VERBS})$`, "i").test(name)) handlers.add(name);
      }
    }
    for (const method of handlers) factory.push(method, routePath || "/api");
  }

  if (/(?:^|\/)pages\/api\//.test(normalizedPath)) {
    const apiPart = normalizedPath.substring(normalizedPath.indexOf("/pages/api/") + 6);
    const routePath = apiPart.replace(/\/index\.[jt]sx?$/, "").replace(/\.[jt]sx?$/, "");
    const methodsFound = new Set<string>();
    const methodChecks = code.match(new RegExp(`(?:req\\.method\\s*===?\\s*|case\\s+)["'\`](${VERBS})["'\`]`, "gi"));
    if (methodChecks) {
      for (const check of methodChecks) {
        const found = check.match(new RegExp(`(${VERBS})`, "i"));
        if (found) methodsFound.add(found[1].toUpperCase());
      }
    }
    if (methodsFound.size === 0) methodsFound.add("GET");
    for (const method of methodsFound) factory.push(method, routePath);
  }

  return factory.endpoints;
}

export function extractEndpointsFromFlutter(filePath: string, content: string): ContractEndpoint[] {
  const factory = endpointFactory(filePath);
  const code = maskComments(content);
  const spans = stringSpans(code);
  const isCode = (index: number) => !isInsideSpan(index, spans);
  const clientRegex = new RegExp(
    `(?:\\b(?:dio|client|http|router|app)\\.|\\.\\.)(${VERBS})\\s*(?:<[^>]+>)?\\s*\\(\\s*(?:Uri\\.parse\\s*\\(\\s*)?["'\`]([^"'\`]+)["'\`]`,
    "gi",
  );
  let match: RegExpExecArray | null;
  while ((match = clientRegex.exec(code)) !== null) {
    if (!isCode(match.index)) continue;
    let rawPath = match[2].replace(/\$\{[^}]*\}/g, "{param}").replace(/\$[A-Za-z_][A-Za-z0-9_]*/g, "{param}");
    if (rawPath.startsWith("http://") || rawPath.startsWith("https://")) {
      try {
        rawPath = new URL(rawPath).pathname;
      } catch {
        /* ignore invalid URL */
      }
    }
    factory.push(match[1], rawPath, lineAt(code, match.index));
  }
  return factory.endpoints;
}

export function extractEndpointsFromLaravel(filePath: string, content: string): ContractEndpoint[] {
  const factory = endpointFactory(filePath);
  const code = maskComments(content);
  const spans = stringSpans(code);
  const isCode = (index: number) => !isInsideSpan(index, spans);
  const isApiFile = filePath.replace(/\\/g, "/").includes("routes/api.php");
  const routeRegex = new RegExp(`Route::(${VERBS})\\s*\\(\\s*["'\`]([^"'\`]+)["'\`]`, "gi");
  const resourceRegex = /Route::apiResource\s*\(\s*["'`]([^"'`]+)["'`]/gi;
  let match: RegExpExecArray | null;

  while ((match = routeRegex.exec(code)) !== null) {
    if (!isCode(match.index)) continue;
    let rawPath = match[2];
    if (isApiFile && !/^\/?api(?:\/|$)/.test(rawPath)) rawPath = `/api/${rawPath.replace(/^\/+/, "")}`;
    factory.push(match[1], rawPath, lineAt(code, match.index));
  }

  while ((match = resourceRegex.exec(code)) !== null) {
    if (!isCode(match.index)) continue;
    const resource = match[1].replace(/^\/+|\/+$/g, "");
    const basePath = isApiFile ? `/api/${resource}` : `/${resource}`;
    const crud = [
      { method: "GET", path: basePath },
      { method: "POST", path: basePath },
      { method: "GET", path: `${basePath}/{param}` },
      { method: "PUT", path: `${basePath}/{param}` },
      { method: "PATCH", path: `${basePath}/{param}` },
      { method: "DELETE", path: `${basePath}/{param}` },
    ];
    for (const item of crud) factory.push(item.method, item.path, lineAt(code, match.index));
  }

  return factory.endpoints;
}

export function extractEndpointsFromPython(filePath: string, content: string): ContractEndpoint[] {
  const factory = endpointFactory(filePath);
  const code = maskComments(content, { hash: true });
  const spans = stringSpans(code);
  const isCode = (index: number) => !isInsideSpan(index, spans);

  const prefixMap = new Map<string, string>();
  const routerRegex = /\b([A-Za-z0-9_]+)\s*=\s*(?:APIRouter|Blueprint)\s*\(/g;
  let match: RegExpExecArray | null;
  while ((match = routerRegex.exec(code)) !== null) {
    if (!isCode(match.index)) continue;
    const args = readBalancedCall(code, match.index + match[0].length);
    const prefix = args.match(/(?:prefix|url_prefix)\s*=\s*["'`]([^"'`]+)["'`]/);
    if (prefix) prefixMap.set(match[1], prefix[1].replace(/\/+$/, ""));
  }

  const joinPrefix = (receiver: string, path: string) => {
    const prefix = prefixMap.get(receiver);
    if (!prefix) return path;
    return `${prefix}/${path.replace(/^\/+/, "")}`;
  };

  const fastApiRegex = new RegExp(`@([A-Za-z0-9_]+)\\.(${VERBS})\\s*\\(\\s*["'\`]([^"'\`]*)["'\`]`, "gi");
  while ((match = fastApiRegex.exec(code)) !== null) {
    if (!isCode(match.index)) continue;
    factory.push(match[2], joinPrefix(match[1], match[3]), lineAt(code, match.index));
  }

  const flaskHead = /@([A-Za-z0-9_]+)\.route\s*\(/g;
  while ((match = flaskHead.exec(code)) !== null) {
    if (!isCode(match.index)) continue;
    const args = readBalancedCall(code, match.index + match[0].length);
    const pathMatch = args.match(/^\s*["'`]([^"'`]*)["'`]/);
    if (!pathMatch) continue;
    const methodsMatch = args.match(/methods\s*=\s*\[([^\]]*)\]/);
    const methods = methodsMatch ? methodsMatch[1].match(new RegExp(`(${VERBS})`, "gi")) || ["GET"] : ["GET"];
    for (const method of methods) {
      factory.push(method, joinPrefix(match[1], pathMatch[1]), lineAt(code, match.index));
    }
  }

  return factory.endpoints;
}

export function extractCodeEndpoints(files: string[], stack: SupportedStack | "auto"): ContractEndpoint[] {
  const allEndpoints: ContractEndpoint[] = [];
  const seen = new Set<string>();

  for (const filePath of files) {
    const fileStack = stack === "auto" ? stackForFile(filePath) : stack;
    if (!fileStack) continue;
    const ext = extname(filePath).toLowerCase();
    if (!STACK_EXTENSIONS[fileStack].includes(ext)) continue;
    try {
      const content = readFileSync(filePath, "utf-8");
      let extracted: ContractEndpoint[] = [];
      switch (fileStack) {
        case "flutter":
          extracted = extractEndpointsFromFlutter(filePath, content);
          break;
        case "laravel":
          extracted = extractEndpointsFromLaravel(filePath, content);
          break;
        case "python":
          extracted = extractEndpointsFromPython(filePath, content);
          break;
        case "go":
          extracted = extractEndpointsFromGo(filePath, content);
          break;
        case "rust":
          extracted = extractEndpointsFromRust(filePath, content);
          break;
        case "node":
          extracted = extractEndpointsFromNode(filePath, content);
          break;
      }
      for (const endpoint of extracted) {
        if (!seen.has(endpoint.canonical)) {
          seen.add(endpoint.canonical);
          allEndpoints.push(endpoint);
        }
      }
    } catch {
      /* ignore unreadable source file */
    }
  }

  return allEndpoints;
}
