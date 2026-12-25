---
title: Especificación de API
tipo: api_spec
estado: activo
fecha: 2026-12-16
tags: [api_spec, vsa, hono, zod, typescript]
---

# Especificación de API y Modelos

> **Living Doc condicional:** solo aplica a proyectos que exponen endpoints HTTP/RPC. Se actualiza de forma incremental únicamente cuando cambian rutas o payloads públicos; la validación granular vive en `src/features/<slice>/*.schema.ts`.

## Modelos de Dominio

### `ResourceDTO`

- `id`: `string`
- `name`: `string`
- `type`: `string`
- `createdAt`: `string` (ISO-8601)

## Endpoints

- **GET /api/resource**
  - **Descripción:** Lista los recursos registrados con paginación acotada.
  - **Query (`ResourceQuerySchema.strict()`):** `limit` (entero `1..100`, opcional), `offset` (entero `>= 0`, opcional).
  - **Invariantes:** colección inmutable ante mutaciones externas; campos extra en query rechazados con `400`.
  - **Respuesta `200 OK`:**

```json
{
  "status": "success",
  "data": [
    {
      "id": "res-1",
      "name": "Default Resource",
      "type": "system",
      "createdAt": "2026-10-27T00:00:00.000Z"
    }
  ]
}
```

  - **Error `400 Bad Request`:** el mensaje proviene de `parsed.error.issues[0]?.message` con fallback `"Parámetro inválido"`.

```json
{
  "error": "Parámetro inválido"
}
```
