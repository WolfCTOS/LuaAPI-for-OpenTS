---
title: Make tunnels passable for water with WaterTunnel
category: feature
release: 0.3.0
targets:
- type: key
  id: WaterTunnel
  effect: added
- type: system
  id: movement-and-terrain
  effect: changed
- type: format
  id: save-games
  effect: changed
credit: [NiTeMind, ZivDero]
---

A tile set or overlay can now set `WaterTunnel=yes` to make Tunnel cells water-passable. A qualifying cell is rated Water, so water movement zones can path through it while land-only zones cannot; blocking overlays, occupiers and the ordinary tunnel entry checks still apply. Saves from builds without the new tile-set and overlay fields are refused because the save layout and game checksum changed.
