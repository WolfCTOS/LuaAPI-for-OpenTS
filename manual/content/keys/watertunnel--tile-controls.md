---
key: WaterTunnel
scope: tile-controls
label: Water-passable tile-set tunnel
see_also: ["system:movement-and-terrain", AllowBurrowing, Land]
when_omitted:
  kind: value
  value: "no"
---

`WaterTunnel=yes` on a tile set makes the set's Tunnel cells water-passable. The value applies to every tile the set produces, including its lettered alternates.

A cell qualifies only when its land type is Tunnel and its tile set has `WaterTunnel=yes`. Other tiles of the set keep the rating their land type gives them. A qualifying cell is rated Water: the `Water`, `WaterBeach`, `Amphibious`, `AmphibiousCrusher` and `AmphibiousDestroyer` movement zones accept it, and land-only movement zones do not. Leave the key at `no` for a tunnel meant for land units.

The key changes only the cell's passability rating. A wall or crushable overlay still decides first, and a blocking occupier such as an active firestorm wall or a terrain object still blocks the cell. The per-step entry checks also still apply, including the `[Tunnel]` terrain figures for the entering object's speed type and the tunnel direction check. Valid tunnel geometry and the tunnel entry code are also required; [Movement and terrain](/systems/movement-and-terrain/#the-zone-map) gives the details.

```ini title="TEMPERAT.INI"
[TileSet0631]      ; example tunnel tile set
SetName=Water tunnel
FileName=WTRTUN
TilesInSet=4
WaterTunnel=yes
```
