---
key: SpreadLimit
summary: Most work one spread pass may do.
see_also: ["system:tiberium", "SpreadPercentage", "GrowthLimit"]
when_omitted:
  kind: value
  value: "25"
  note: A spread pass uses a budget of at most 25.
---

`SpreadLimit` is the upper limit on the work of one [spread pass](/systems/tiberium/#spread). A pass seeds with a random budget from 1 up to this limit, drawn against the type's spread queue.

The limit before randomization is the queue length multiplied by [`SpreadPercentage`](/keys/spreadpercentage/), raised to 5 if lower, and then cut to `SpreadLimit` if higher. A value below 5 therefore caps the pass below the usual floor of 5, and `SpreadLimit=1` makes every pass use a budget of one. Values below 1 are read as 1, including non-numeric text that the rules parser reads as 0.

Changing `SpreadLimit` does not affect [growth passes](/systems/tiberium/#growth), which use [`GrowthLimit`](/keys/growthlimit/). The limit is the most work a pass may do; it does not guarantee that many cells are seeded, because a queued cell with no free neighbor spends no budget and a queued cell with several free neighbors can seed more than one new cell in the same pass.
