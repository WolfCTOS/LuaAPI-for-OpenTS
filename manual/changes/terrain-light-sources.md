---
title: Let terrain objects emit light
category: feature
release: 0.3.0
targets:
- type: key
  id: IsLightEnabled
  effect: added
- type: key
  id: LightVisibility
  scope: terraintype
  effect: added
- type: key
  id: LightIntensity
  scope: terraintype
  effect: added
- type: key
  id: LightRedTint
  scope: terraintype
  effect: added
- type: key
  id: LightGreenTint
  scope: terraintype
  effect: added
- type: key
  id: LightBlueTint
  scope: terraintype
  effect: added
- type: format
  id: save-games
  effect: changed
credit: [ZivDero]
---

A TerrainType can now emit its own light. Set `IsLightEnabled=yes` and a positive `LightIntensity`, together with `LightVisibility`, `LightRedTint`, `LightGreenTint` and `LightBlueTint`. Placing an object of the type creates and enables a light source at its cell center, and destroying or removing the object switches the light off and deletes it. A type that omits the settings stays unlit, and structure lights are unchanged.

The link between a terrain object and its light is saved with the game, so deleting the object after loading a save removes its light. Saves from earlier builds are refused, as the saved terrain type and object records and the game checksum include the new settings.
