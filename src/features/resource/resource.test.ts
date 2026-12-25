import { describe, expect, it } from "bun:test";
import { hc } from "hono/client";
import { ResourceQuerySchema } from "./resource.schema";
import { ResourceService } from "./resource.service";
import { createResourceRoutes, type ResourceAppType } from "./resource.route";

describe("Vertical Slice: resource (Canonical Triad Suite)", () => {
  describe("1. Boundary & Schema Contract", () => {
    it("valida parámetros de consulta según contrato Zod .strict() y rechaza entradas inválidas", () => {
      const valid = ResourceQuerySchema.safeParse({ limit: "10", offset: "0" });
      expect(valid.success).toBe(true);
      if (valid.success) {
        expect(valid.data).toEqual({ limit: 10, offset: 0 });
      }

      const invalidType = ResourceQuerySchema.safeParse({ limit: "abc" });
      expect(invalidType.success).toBe(false);

      const outOfBounds = ResourceQuerySchema.safeParse({ limit: "101" });
      expect(outOfBounds.success).toBe(false);

      const extraField = ResourceQuerySchema.safeParse({ limit: "10", unexpected: "1" });
      expect(extraField.success).toBe(false);
    });

    it("el endpoint GET /api/resource rechaza parámetros inválidos o campos extra con 400 Bad Request", async () => {
      const app = createResourceRoutes();

      const resBadLimit = await app.request("/api/resource?limit=invalido");
      expect(resBadLimit.status).toBe(400);
      const badLimitBody = await resBadLimit.json();
      expect(typeof badLimitBody.error).toBe("string");

      const resStrict = await app.request("/api/resource?extra=foo");
      expect(resStrict.status).toBe(400);
      const strictBody = await resStrict.json();
      expect(typeof strictBody.error).toBe("string");
    });
  });

  describe("2. Business Happy Path", () => {
    it("el servicio retorna la lista de recursos existentes con datos deterministas", () => {
      const service = new ResourceService();
      const resources = service.listResources();
      expect(resources.length).toBe(1);
      expect(resources[0]).toEqual({
        id: "res-1",
        name: "Default Resource",
        type: "system",
        createdAt: "2026-10-27T00:00:00.000Z",
      });
    });

    it("el endpoint GET /api/resource responde con 200 OK y payload estructurado vía Hono RPC", async () => {
      const app = createResourceRoutes();
      const client = hc<ResourceAppType>("http://localhost", {
        fetch: (input: RequestInfo | URL, init?: RequestInit) => app.request(input, init),
      });
      const res = await client.api.resource.$get({ query: { limit: "10" } });
      expect(res.status).toBe(200);
      const body = await res.json();
      expect(body).toEqual({
        status: "success",
        data: [
          {
            id: "res-1",
            name: "Default Resource",
            type: "system",
            createdAt: "2026-10-27T00:00:00.000Z",
          },
        ],
      });
    });
  });

  describe("3. Domain Invariants & Edge Cases", () => {
    it("preserva la inmutabilidad de la colección interna ante modificaciones externas", () => {
      const service = new ResourceService();
      const listA = service.listResources();
      listA.push({ id: "res-fake", name: "Infiltrated", type: "custom", createdAt: "2026-11-22" });
      listA[0].name = "Mutated";

      const listB = service.listResources();
      expect(listB.length).toBe(1);
      expect(listB[0]).toEqual({
        id: "res-1",
        name: "Default Resource",
        type: "system",
        createdAt: "2026-10-27T00:00:00.000Z",
      });
    });

    it("aplica offset y limit sin desbordar la colección", () => {
      const service = new ResourceService();
      expect(service.listResources({ offset: 1, limit: 10 })).toEqual([]);
      expect(service.listResources({ offset: 0, limit: 1 }).length).toBe(1);
    });
  });
});
