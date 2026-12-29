---
key: EBoltColor2
scope: weapontype
label: Electric bolt second line color
see_also: [IsElectricBolt, EBoltColor1, EBoltColor3]
when_omitted:
  kind: value
  value: "82,81,255"
---

`EBoltColor2` sets the color of the second line of an [`IsElectricBolt=yes`](/keys/iselectricbolt/) bolt, as red, green and blue values from `0` to `255`. The default `82,81,255` is blue-violet.

```ini title="rules.ini"
[MyTeslaBolt] ; example WeaponType
IsElectricBolt=yes
EBoltColor2=82,81,255
```

The three lines have independent jagged paths. This line is drawn first, under [`EBoltColor3`](/keys/eboltcolor3/) and [`EBoltColor1`](/keys/eboltcolor1/).

At the medium and high detail levels, each channel above `0` is blended onto the picture beneath, while a `0` channel leaves that channel of the picture unchanged. At the lowest detail level, the line is drawn as a plain shaded line in the full color.

:::note[A partial triplet reads as the default]
`EBoltColor2=82` names one channel where three are needed, so the color keeps its default and the debug log records the line; [INI syntax](/formats/ini-syntax/#malformed-values) has the rule.
:::
