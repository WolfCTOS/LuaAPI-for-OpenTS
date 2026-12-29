---
key: FilterFromBandBoxSelection
summary: Keeps an object type out of a mixed band selection.
see_also: [Selectable, FilterBandBoxSelection, "system:band-selection"]
when_omitted:
  kind: value
  value: "no"
---

`FilterFromBandBoxSelection=yes` marks a structure, infantry, vehicle or aircraft type that a band box leaves out when the box also catches eligible types without the flag. A box that catches only flagged types still selects them. When a Shift band adds to an existing selection, flagged types join only if the selection already contains a flagged type. Holding Alt or setting [`FilterBandBoxSelection=no`](/keys/filterbandboxselection/) skips the filter. [Band selection](/systems/band-selection/#filtered-types) describes every case.
