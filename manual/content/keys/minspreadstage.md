---
key: MinSpreadStage
summary: The lowest growth stage at which a Tiberium cell can spread.
see_also: ["system:tiberium", "SpreadPercentage", "SpreadSpawnStage"]
when_omitted:
  kind: value
  value: "5"
---

A cell of this Tiberium type can spread only from this growth stage or higher. A cell at the threshold stage itself spreads, and a cell at stage 0 never spreads, whatever the value.

Accept values from `1` to `11`, the type's growth stages. A lower value is raised to `1` and a higher value is lowered to `11`. Each rules file reads the type's section again: a file that omits the key keeps the value read so far, and a later file that sets it replaces that value.

[Spread](/systems/tiberium/#spread) covers the other tests a cell must pass before it seeds a neighbor.
