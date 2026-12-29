---
key: AllowedTiberiums
summary: Limits which Tiberium types can take root on the tiles of a theater tile set.
see_also: [AllowTiberium, "system:tiberium"]
when_omitted:
  kind: value
  value: "none"
  note: An empty list, which lets every Tiberium type pass this check.
---

`AllowedTiberiums=` is a comma-separated list of Tiberium type names, each a section registered in [`[Tiberiums]`](/systems/tiberium/#tiberium-types). A cell whose tile belongs to the set refuses to start any Tiberium type that is not on the list. The value applies to every tile the set produces, including its lettered alternates.

An empty list, or a list of `none`, adds no type restriction. [`AllowTiberium=`](/keys/allowtiberium/) still decides whether the set accepts Tiberium at all: with `AllowTiberium=no`, no type starts on the set's tiles even when it is listed here. Every other condition in [Spread](/systems/tiberium/#spread) also still applies.

Tiberium that the map already places on a restricted tile stays and keeps growing. The list only affects new patches, from spread and from every seed listed under [Other sources of Tiberium](/systems/tiberium/#other-sources-of-tiberium).

A restricted set refuses a Tiberium placement check that names no type. Type names are matched without regard to case. Naming a type the game has not registered yet creates a new Tiberium type when one of the four slots is free, as other Tiberium type lists do; once all four slots are filled, that name is skipped.

```ini title="TEMPERAT.INI"
[TileSet0631]      ; example cliff set
SetName=Riverbank cliffs
FileName=RVCLIF
TilesInSet=8
AllowTiberium=yes
AllowedTiberiums=Riparius, Cruentus
```
