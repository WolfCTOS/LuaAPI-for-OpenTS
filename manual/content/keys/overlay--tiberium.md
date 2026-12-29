---
key: Overlay
scope: tiberium
label: First Tiberium overlay
summary: The first overlay of a Tiberium type's overlay set.
see_also: ["system:tiberium", "Image", "Variety", "UseSlopes"]
when_omitted:
  kind: inherited
  note: The first overlay of the `Image` preset, or the set from an earlier rules file. With no overlay set to inherit, the type has no artwork.
---

`Overlay` names the first overlay of this Tiberium type's overlay set, in any letter case. It overrides the first overlay that [`Image`](/keys/image/#scope-tiberium) selects. The name must match an overlay in `[OverlayTypes]`.

[`Variety`](/keys/variety/#scope-tiberium) flat overlays follow it in the `[OverlayTypes]` list, and when [`UseSlopes=yes`](/keys/useslopes/#scope-tiberium), eight more slope overlays follow those. Every overlay in that run must be declared and have [`Tiberium=yes`](/keys/tiberium/#scope-overlaytype).

Setting `Overlay` lets a type omit `Image`. The engine checks the whole run before using it. A name that matches no declared overlay, a run that passes the end of the overlay list, a `Variety` below 1, or an overlay in the run that lacks `Tiberium=yes` discards the section's `Overlay`, `Variety` and `UseSlopes` together. The type keeps the artwork that its `Image` preset or an earlier rules file gave it, and the debug log reports the ignored range.
