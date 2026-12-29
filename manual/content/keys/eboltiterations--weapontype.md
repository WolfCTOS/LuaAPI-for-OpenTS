---
key: EBoltIterations
scope: weapontype
label: Electric bolt draw iterations
see_also: [IsElectricBolt, EBoltSegmentCount]
when_omitted:
  kind: value
  value: "1"
---

`EBoltIterations` sets how many times the three lines of an [`IsElectricBolt=yes`](/keys/iselectricbolt/) bolt are drawn over each other, each time with fresh random deviations.

```ini title="rules.ini"
[MyTeslaBolt] ; example WeaponType
IsElectricBolt=yes
EBoltIterations=1
```

The value is limited to `1` through `8`. A value of `0` or less is treated as `1`, and values above `8` are treated as `8`. Higher values draw a denser bolt and do not change the weapon's firing, ammunition or damage.
