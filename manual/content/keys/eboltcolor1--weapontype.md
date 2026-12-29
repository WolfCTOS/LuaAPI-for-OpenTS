---
key: EBoltColor1
scope: weapontype
label: Electric bolt first line color
see_also: [IsElectricBolt, EBoltColor2, EBoltColor3]
when_omitted:
  kind: value
  value: "255,255,255"
---

`EBoltColor1` sets the color of the first line of an [`IsElectricBolt=yes`](/keys/iselectricbolt/) bolt, as red, green and blue values from `0` to `255`. The default `255,255,255` is white.

```ini title="rules.ini"
[MyTeslaBolt] ; example WeaponType
IsElectricBolt=yes
EBoltColor1=255,255,255
```

The three lines have independent jagged paths. This line is drawn last, over the lines of [`EBoltColor2`](/keys/eboltcolor2/) and [`EBoltColor3`](/keys/eboltcolor3/).

At the medium and high detail levels, each channel above `0` is blended onto the picture beneath, while a `0` channel leaves that channel of the picture unchanged. At the lowest detail level, the line is drawn as a plain shaded line in the full color.

:::note[A partial triplet reads as the default]
`EBoltColor1=255` names one channel where three are needed, so the color keeps its default and the debug log records the line; [INI syntax](/formats/ini-syntax/#malformed-values) has the rule.
:::
