---
key: LightVisibility
scope: terraintype
label: Terrain object light radius
see_also: [IsLightEnabled, LightIntensity, LightRedTint, LightGreenTint, LightBlueTint]
when_omitted:
  kind: value
  value: "5000"
---

```ini title="rules.ini"
[MYLAMP] ; example TerrainType
IsLightEnabled=yes
LightVisibility=2560  ; ten cells at 256 leptons each
LightIntensity=0.2
LightRedTint=0.05
LightGreenTint=0.05
LightBlueTint=0.01
```

The value is a radius in leptons, not cells. A cell is 256 leptons across, so the built-in `5000` reaches a little over nineteen cells.

The object's [`LightIntensity`](/keys/lightintensity/#scope-terraintype) and its three tints are strongest at its center and fall off in a straight line to nothing at this radius. A wider radius therefore also lights every cell already inside it more strongly.

The radius has no effect unless [`IsLightEnabled=yes`](/keys/islightenabled/) and `LightIntensity` is above `0`.

:::caution[Keep the radius above zero]
Set `LightVisibility` above `0` on any terrain object with a light. A terrain object is centered on its cell, so at `0` the game divides by zero when it lights that cell, which crashes the game.
:::
