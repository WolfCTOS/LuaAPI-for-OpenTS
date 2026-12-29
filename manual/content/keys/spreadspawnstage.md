---
key: SpreadSpawnStage
summary: The growth stage at which newly spread Tiberium starts.
see_also: ["system:tiberium", "MinSpreadStage"]
when_omitted:
  kind: value
  value: "5"
---

A cell that receives this Tiberium type from a [spread pass](/systems/tiberium/#spread) or from a blossom tree's seeding starts at this growth stage. Other sources, such as crates, meteor impacts and spilled harvester loads, keep their own starting stages.

Accept values from `0` to `11`, the type's growth stages. A lower value is raised to `0` and a higher value is lowered to `11`. Each rules file reads the type's section again: a file that omits the key keeps the value read so far, and a later file that sets it replaces that value.
