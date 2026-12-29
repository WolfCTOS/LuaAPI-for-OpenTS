---
key: IsLightEnabled
summary: Makes a terrain object emit a light of its own.
see_also: [LightIntensity, LightVisibility, LightRedTint, LightGreenTint, LightBlueTint]
when_omitted:
  kind: value
  value: "no"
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

The flag gives each placed terrain object of the type a light source. The light is created and switched on when the object is placed on the map, using `LightVisibility`, `LightIntensity` and the three tints from the type. It lights the cells around the object the same way a structure's light does.

A light source is created only when this flag is `yes` and `LightIntensity` is above `0`. When either condition is not met, the object has no light and the other light keys have no effect. The flag is off by default, so a terrain type that omits it is unlit.

The link between a terrain object and its light is kept in saves. Destroying or removing the object switches the light off and releases it, including after a game is loaded.
