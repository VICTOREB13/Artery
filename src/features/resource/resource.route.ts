import { Hono } from "hono";
import { ResourceQuerySchema } from "./resource.schema";
import { ResourceService } from "./resource.service";

export function createResourceRoutes(service = new ResourceService()) {
  const app = new Hono();

  const routes = app.get("/api/resource", (c) => {
    const parsed = ResourceQuerySchema.safeParse(c.req.query());
    if (!parsed.success) {
      return c.json({ error: parsed.error.issues[0]?.message || "Parámetro inválido" }, 400);
    }
    const data = service.listResources(parsed.data);
    return c.json({ status: "success", data }, 200);
  });

  return routes;
}

export type ResourceAppType = ReturnType<typeof createResourceRoutes>;
