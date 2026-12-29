---
key: UseSlopes
scope: tiberium
label: Tiberium slope overlays
summary: Whether a Tiberium type has separate artwork for sloped ground.
see_also: ["system:tiberium", "Overlay", "Variety", "Image"]
when_omitted:
  kind: inherited
  note: Whether the `Image` preset or an earlier rules file gave the type slope overlays. With no overlay set to inherit, no.
---

`UseSlopes=yes` gives the type eight slope overlays, two for each of the four simple slopes, immediately after its [`Variety`](/keys/variety/#scope-tiberium) flat overlays. `UseSlopes=no` gives it none. The key overrides the [`Image`](/keys/image/#scope-tiberium) preset: `Image=2` has no slope overlays, and the other presets have eight.

A type with no slope overlays cannot spread onto a slope and draws nothing on one. A type with them uses the slope overlays for the four simple slopes.

When `UseSlopes=yes`, the eight overlays must exist after the flat run that starts at [`Overlay`](/keys/overlay/#scope-tiberium) and must all have [`Tiberium=yes`](/keys/tiberium/#scope-overlaytype). If they do not, the engine discards the section's `Overlay`, `Variety` and `UseSlopes` together and keeps the type's earlier artwork. Growth stages do not depend on this key; every type has twelve.
