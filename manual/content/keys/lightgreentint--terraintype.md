---
key: LightGreenTint
scope: terraintype
label: Terrain object green light tint
see_also: [IsLightEnabled, LightRedTint, LightBlueTint, LightIntensity, LightVisibility]
when_omitted:
  kind: value
  value: "1000"
---

```ini title="rules.ini"
[MYLAMP] ; example TerrainType
IsLightEnabled=yes
LightVisibility=4000
LightIntensity=0.01
LightRedTint=0.01
LightGreenTint=1.5
LightBlueTint=0.01
```

The value is how much green the terrain object's light adds to the ground around it. At the object's cell, `LightGreenTint=1` adds as much green as a map at [`Green=1`](/keys/green/) already has. The addition falls off in a straight line to nothing at [`LightVisibility`](/keys/lightvisibility/#scope-terraintype), like [`LightIntensity`](/keys/lightintensity/#scope-terraintype). A negative value takes green out instead.

The balance between the three tints gives the light its color; [`LightRedTint`](/keys/lightredtint/#scope-terraintype) explains how they combine. Set all three tints on any terrain object with a light. [`LightIntensity`](/keys/lightintensity/#scope-terraintype) explains what the built-in `1000` does to the ground. The tint has no effect unless [`IsLightEnabled=yes`](/keys/islightenabled/) and `LightIntensity` is above `0`.

A later rules file can wipe out a fractional value. If any later rules file contains the terrain type's section but not this key, the stored value loses its fraction. A `1.5` green drops to `1`, and a `0.01` green drops to `0`, which removes it from the light.
