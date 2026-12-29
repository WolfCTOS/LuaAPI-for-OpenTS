---
key: IsElectricBolt
scope: weapontype
label: Electric bolt drawing
see_also: [IsLaser, EBoltColor1, EBoltColor2, EBoltColor3, EBoltSegmentCount, EBoltLifetime, EBoltIterations, EBoltDeviation, "system:firing-geometry"]
when_omitted:
  kind: value
  value: "no"
---

`IsElectricBolt=yes` draws a jagged bolt of three colored lines from the firing point to the target whenever the weapon fires. It does not need [`IsLaser=yes`](/keys/islaser/); if both keys are set, only the electric bolt is drawn and the laser beam and its screen glow are not. The bolt is drawing only; the weapon still launches its projectile, spends ammunition and deals its damage as usual, and only `IsLaser=yes` also spends a structure's turret charge as [`Charges`](/keys/charges/) describes.

```ini title="rules.ini"
[MyTeslaBolt]            ; example WeaponType
IsElectricBolt=yes
EBoltColor1=255,255,255
EBoltColor2=82,81,255
EBoltColor3=82,81,255
EBoltSegmentCount=8
EBoltLifetime=17
EBoltIterations=1
EBoltDeviation=1.0
Damage=100
Projectile=InvisibleLow ; a BulletType, registered by a weapon naming it as its Projectile
Warhead=Electric
```

All of the bolt's settings, and the firing point it starts from, come from the weapon slot that fired, not from the object's first slot. [Firing geometry and beam weapons](/systems/firing-geometry/#electric-bolts) describes the drawn bolt, its expiry and its random source.
