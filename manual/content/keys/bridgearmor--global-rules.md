---
key: BridgeArmor
scope: global-rules
label: Bridge armor class
summary: The armor class applied to bridge health damage when UseBridgeHealth is on.
see_also: [UseBridgeHealth, BridgeStrength, Verses, Modifier]
when_omitted:
  kind: computed
  note: No armor class is applied, so every eligible hit adds its full raw damage.
---

```ini title="rules.ini"
[CombatDamage]
UseBridgeHealth=yes
BridgeArmor=concrete
```

With [`UseBridgeHealth=yes`](/keys/usebridgehealth/), `BridgeArmor` names the armor class used for damage to bridge sections. The value is any class from `[ArmorTypes]`: the built-in `none`, `wood`, `light`, `heavy` and `concrete`, or a custom class. Each eligible blast's damage is multiplied by the warhead's [`Verses`](/keys/verses/) or [`Modifier`](/keys/modifier/#modifierarmor-on-a-warhead) entry for that class. Only the armor table applies; the warhead's modifier for the kind of object does not.

The product is truncated to a whole number. A positive product below 1 adds 1 damage, and a `0%` entry adds none. For example, with `BridgeStrength=1000` and `BridgeArmor=concrete`, a 500-damage blast from a warhead with `Verses=...,50%` against `concrete` adds 250 damage.

When the key is omitted or empty, every eligible hit adds its full raw damage. An unrecognized armor name is logged and uses `none`. The key has no effect while `UseBridgeHealth` is `no` or omitted.
