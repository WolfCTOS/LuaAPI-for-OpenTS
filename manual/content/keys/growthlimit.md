---
key: GrowthLimit
summary: Most cells one growth pass may ripen.
see_also: ["system:tiberium", "GrowthPercentage", "SpreadLimit"]
when_omitted:
  kind: value
  value: "50"
  note: A growth pass takes at most 50 cells from the growth queue.
---

`GrowthLimit` is the upper limit on the work of one [growth pass](/systems/tiberium/#growth). A pass takes a random number of cells from the type's growth queue, from 1 up to this limit, and grows each one that still holds this type.

The limit before randomization is the queue length multiplied by [`GrowthPercentage`](/keys/growthpercentage/), raised to 5 if lower, and then cut to `GrowthLimit` if higher. A value below 5 therefore caps the pass below the usual floor of 5, and `GrowthLimit=1` makes every pass take exactly one cell. Values below 1 are read as 1, including non-numeric text that the rules parser reads as 0.

Changing `GrowthLimit` does not affect [spread passes](/systems/tiberium/#spread), which use [`SpreadLimit`](/keys/spreadlimit/). The limit is the most work a pass may do; it does not guarantee that many cells ripen, because a cell that no longer holds this type still uses up a place in the pass.
