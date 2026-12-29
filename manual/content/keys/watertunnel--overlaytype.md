---
key: WaterTunnel
scope: overlaytype
label: Water-passable tunnel overlay
see_also: ["system:movement-and-terrain", Land, NoUseTileLandType]
when_omitted:
  kind: value
  value: "no"
---

`WaterTunnel=yes` makes a cell that reports the Tunnel land type water-passable while this overlay covers it. The overlay does not change a cell of any other land type: setting it on an overlay placed over Clear or Water ground does not make that ground a water tunnel.

The cell's Tunnel land type can come from the overlay's [`Land`](/keys/land/) or from the tile beneath it, as [`NoUseTileLandType`](/keys/nousetilelandtype/) decides. A qualifying cell is rated Water, so water movement zones accept it and land-only movement zones do not. Use an overlay without the key to leave a land tunnel open to land units.

A wall or crushable overlay still decides first, and a blocking occupier such as an active firestorm wall or a terrain object still blocks the cell. The per-step entry checks also still apply, including the `[Tunnel]` terrain figures for the entering object's speed type and the tunnel direction check. Valid tunnel geometry and the tunnel entry code are also required; [Movement and terrain](/systems/movement-and-terrain/#the-zone-map) gives the details.

```ini title="rules.ini"
[WATER_TUNNEL]  ; an OverlayType registered in [OverlayTypes]
Land=Tunnel
WaterTunnel=yes
```
