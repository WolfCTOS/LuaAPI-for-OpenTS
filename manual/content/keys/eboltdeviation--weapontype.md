---
key: EBoltDeviation
scope: weapontype
label: Electric bolt deviation
see_also: [IsElectricBolt, EBoltSegmentCount]
when_omitted:
  kind: value
  value: "1.0"
---

`EBoltDeviation` scales how far each jagged point of an [`IsElectricBolt=yes`](/keys/iselectricbolt/) bolt may stray from the straight line between the firing point and the target.

```ini title="rules.ini"
[MyTeslaBolt] ; example WeaponType
IsElectricBolt=yes
EBoltDeviation=1.0
```

A value of `0` draws straight lines. The value is limited to `0` through `8`: negative values are treated as `0`, larger values as `8`, and a value that is not a finite number uses `1.0`. The default is `1.0`.

For each interior point, the maximum displacement on each axis is `floor(EBoltDeviation * distance * 23 / 256)` leptons, where `distance` is the distance from the firing point to the target in leptons. A cell is 256 leptons, so at the default `1.0` each axis can move by about 9 percent of the distance. The bolt's random displacement uses the game's presentation random generator, not the synchronized simulation generator.
