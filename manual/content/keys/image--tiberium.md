---
key: Image
scope: tiberium
label: Tiberium overlay preset
see_also: ["system:tiberium", "Overlay", "Variety", "UseSlopes"]
when_omitted:
  kind: inherited
  note: The type's existing set from an earlier rules file, or none unless `Overlay` defines a set.
---

`Image` selects a preset overlay set that draws this Tiberium type:

| Value | Overlay set |
| --- | --- |
| `1`, or any value not listed here | The standard Tiberium set |
| `2` | The large-Tiberium set |
| `3` | The second Tiberium set |
| `4` | The third Tiberium set |
| `-1` | None, the same as leaving the key out |

[`Overlay`](/keys/overlay/#scope-tiberium), [`Variety`](/keys/variety/#scope-tiberium) and [`UseSlopes`](/keys/useslopes/#scope-tiberium) override the first overlay, the number of flat overlays and the slope overlays that `Image` sets. A type can use those keys with no `Image` at all. Every preset has twelve growth stages, and the artwork keys do not change that count or the type's [`Value`](/keys/value/#scope-tiberium).

Only the large-Tiberium set has no slope overlays, so a type that uses it never spreads onto a slope and is not drawn on one. [`UseSlopes=yes`](/keys/useslopes/#scope-tiberium) can change that when enough consecutive overlays follow the flat ones.

:::caution[Give every Tiberium type an overlay set]
Set `Image`, or set `Overlay` with enough consecutive overlays marked `Tiberium=yes`. A type with neither has no overlay set: no overlay belongs to it, and it cannot place or draw Tiberium.
:::
