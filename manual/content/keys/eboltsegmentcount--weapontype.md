---
key: EBoltSegmentCount
scope: weapontype
label: Electric bolt segment count
see_also: [IsElectricBolt, EBoltDeviation, EBoltIterations]
when_omitted:
  kind: value
  value: "8"
---

`EBoltSegmentCount` sets how many segments each of the three lines of an [`IsElectricBolt=yes`](/keys/iselectricbolt/) bolt is made from. A larger number gives a more jagged bolt.

```ini title="rules.ini"
[MyTeslaBolt] ; example WeaponType
IsElectricBolt=yes
EBoltSegmentCount=8
```

The value is limited to `0` through `32`. A value of `0`, `1` or a negative number draws one straight segment. Values above `32` are treated as `32`. Each interior point rolls its own sideways displacement from [`EBoltDeviation`](/keys/eboltdeviation/), so a bolt with `EBoltDeviation=0` stays straight whatever this value is.
