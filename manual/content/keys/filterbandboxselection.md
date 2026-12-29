---
key: FilterBandBoxSelection
summary: Turns the per-type band selection filter on or off.
see_also: [FilterFromBandBoxSelection, "system:band-selection"]
when_omitted:
  kind: value
  value: "yes"
---

`FilterBandBoxSelection=yes` under `[Options]` in `SUN.INI` makes a band selection leave out types with [`FilterFromBandBoxSelection=yes`](/keys/filterfrombandboxselection/) when the box also catches unflagged types. `FilterBandBoxSelection=no` selects every eligible object in the box. Holding Alt skips the filter for one band whatever this setting says. [Band selection](/systems/band-selection/#filtered-types) describes the mixed, flagged-only and additive cases.
