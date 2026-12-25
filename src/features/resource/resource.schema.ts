import { z } from "zod";

/**
 * Canonical SDD Schema for 'resource' vertical slice.
 */
export interface ResourceDTO {
  id: string;
  name: string;
  type: string;
  createdAt: string;
}

export const ResourceQuerySchema = z
  .object({
    limit: z.coerce.number().int().min(1).max(100).optional(),
    offset: z.coerce.number().int().min(0).optional(),
  })
  .strict();

export type ResourceQuery = z.infer<typeof ResourceQuerySchema>;
