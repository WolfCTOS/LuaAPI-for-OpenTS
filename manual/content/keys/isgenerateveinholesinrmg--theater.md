---
key: IsGenerateVeinholesInRMG
scope: theater
label: Random map veinholes
see_also: [IsArctic, VeinholeMonsters, Biome]
when_omitted:
  kind: context-dependent
  note: "`yes` for TEMPERATE and every other theater with `IsArctic=no`; `no` for SNOW and every other theater with `IsArctic=yes`."
---

`IsGenerateVeinholesInRMG` controls whether the [random map generator](/systems/map-generation/) runs its veinhole pass in this theater. With `yes`, the generator tries to place [`VeinholeMonsters`](/keys/veinholemonsters/) monsters before it grows tiberium. With `no`, the pass is skipped and the generated map gets no veinholes.

```ini title="rules.ini"
[SNOW]
IsGenerateVeinholesInRMG=yes  ; lets snow maps generate veinholes
```

The setting does not change which maps the generator accepts, and it adds no tiberium setting. Turning it on in a theater that had it off changes the random sequence the later passes use, so the same seed can produce different results, including different tiberium placement.
