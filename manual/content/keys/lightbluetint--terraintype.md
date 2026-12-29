---
key: LightBlueTint
scope: terraintype
label: Terrain object blue light tint
see_also: [IsLightEnabled, LightRedTint, LightGreenTint, LightIntensity, LightVisibility]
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
LightGreenTint=0.01
LightBlueTint=0.7
```

The value is how much blue the terrain object's light adds to the ground around it. At the object's cell, `LightBlueTint=1` adds as much blue as a map at [`Blue=1`](/keys/blue/) already has. The addition falls off in a straight line to nothing at [`LightVisibility`](/keys/lightvisibility/#scope-terraintype), like [`LightIntensity`](/keys/lightintensity/#scope-terraintype). A negative value takes blue out instead.

The balance between the three tints gives the light its color; [`LightRedTint`](/keys/lightredtint/#scope-terraintype) explains how they combine. Set all three tints on any terrain object with a light. [`LightIntensity`](/keys/lightintensity/#scope-terraintype) explains what the built-in `1000` does to the ground. The tint has no effect unless [`IsLightEnabled=yes`](/keys/islightenabled/) and `LightIntensity` is above `0`.

A later rules file can wipe out a fractional value. If any later rules file contains the terrain type's section but not this key, the stored value loses its fraction. A `0.7` blue drops to `0`, which removes it from the light.
