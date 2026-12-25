import type { ResourceDTO, ResourceQuery } from "./resource.schema";

export class ResourceService {
  private resources: ResourceDTO[] = [
    {
      id: "res-1",
      name: "Default Resource",
      type: "system",
      createdAt: "2026-10-27T00:00:00.000Z",
    },
  ];

  public listResources(query?: ResourceQuery): ResourceDTO[] {
    const start = query?.offset ?? 0;
    const end = query?.limit !== undefined ? start + query.limit : undefined;
    return this.resources.slice(start, end).map((item) => ({ ...item }));
  }
}
