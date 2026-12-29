---
key: LightIntensity
scope: terraintype
label: Terrain object light intensity
see_also: [IsLightEnabled, LightVisibility, LightRedTint, LightGreenTint, LightBlueTint]
when_omitted:
  kind: value
  value: "0"
---

```ini title="rules.ini"
[MYLAMP] ; example TerrainType
IsLightEnabled=yes
LightVisibility=2560
LightIntensity=0.2
LightRedTint=0.05
LightGreenTint=0.05
LightBlueTint=0.01
```

The value is how much light the terrain object adds to the cells around it, as a fraction of full daylight. At the object's cell, `LightIntensity=1` adds as much light as a map at [`Ambient=1`](/keys/ambient/) already has. The added light falls off in a straight line to nothing at [`LightVisibility`](/keys/lightvisibility/#scope-terraintype).

The object gets a light source only when its type sets [`IsLightEnabled=yes`](/keys/islightenabled/) and `LightIntensity` is above `0`. A value of `0` or less gives the object no light at all, and its radius and tints then have no effect. The light is created and switched on when the object is placed on the map. It is switched off when the object is destroyed and deleted with it.

A later rules file can wipe out a fractional value. If any later rules file contains the terrain type's section but not this key, the stored value loses its fraction: a `0.2` light goes out entirely and a `1.5` light drops to `1`. The three tints lose their fractions the same way.
