---
key: EBoltLifetime
scope: weapontype
label: Electric bolt lifetime
see_also: [IsElectricBolt, EBoltIterations]
when_omitted:
  kind: value
  value: "17"
---

`EBoltLifetime` sets how many game frames an [`IsElectricBolt=yes`](/keys/iselectricbolt/) bolt stays drawn.

```ini title="rules.ini"
[MyTeslaBolt] ; example WeaponType
IsElectricBolt=yes
EBoltLifetime=17
```

The value is limited to `0` through `60`. Values above `60` are treated as `60`, and negative values as `0`. A lifetime of `0` draws no bolt at all. The bolt is redrawn on each drawn frame with fresh random deviations while its age is below this value, and is removed once its age reaches it. [Firing geometry and beam weapons](/systems/firing-geometry/#electric-bolts) describes the lifetime and random source.
