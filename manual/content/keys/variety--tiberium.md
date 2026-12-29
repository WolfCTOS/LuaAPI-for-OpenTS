---
key: Variety
scope: tiberium
label: Tiberium flat overlay count
summary: The number of flat overlays in a Tiberium type's overlay set.
see_also: ["system:tiberium", "Overlay", "UseSlopes", "Image"]
when_omitted:
  kind: inherited
  note: The count from the `Image` preset or an earlier rules file, which is 12 for every preset. When `Overlay` starts a set with no `Image`, 12.
---

`Variety` sets how many consecutive overlays, starting at [`Overlay`](/keys/overlay/#scope-tiberium), hold the flat ground artwork. It must be at least 1. It overrides the 12 flat overlays of the [`Image`](/keys/image/#scope-tiberium) preset. A flat cell picks one of these overlays from its map position.

When [`UseSlopes=yes`](/keys/useslopes/#scope-tiberium), the eight slope overlays follow these `Variety` overlays, so the run needs `Variety + 8` consecutive overlay types. The engine discards the section's `Overlay`, `Variety` and `UseSlopes` together when `Variety` is below 1, when the run does not fit in `[OverlayTypes]`, or when an overlay in the run lacks `Tiberium=yes`. [Overlay](/keys/overlay/#scope-tiberium) states what the type keeps when that happens.

`Variety` changes only the artwork. Every Tiberium type keeps its twelve growth stages and its [`Value`](/keys/value/#scope-tiberium): a type with 4 or 20 flat overlays still grows from stage 0 to stage 11 and is harvested at the same value per stage.
