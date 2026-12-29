---
key: HideWakeWhenCloaked
scope: unittype
label: Hide wake while cloaked
summary: Whether a fully cloaked drive vehicle creates no moving wake and hides its idle wake.
see_also: [WakeAnim, IdleWakeAnim, WakeAnimRate, Cloakable]
when_omitted:
  kind: value
  value: "no"
---

```ini title="art.ini"
[MYHOVERCRAFT] ; the Image ID of a drive vehicle
WakeAnim=MYWAKE
IdleWakeAnim=MYWAKEIDLE
HideWakeWhenCloaked=yes
```

When `HideWakeWhenCloaked=yes`, a fully cloaked drive vehicle creates no moving wake and its attached [`IdleWakeAnim`](/keys/idlewakeanim/) is hidden. The check applies only while the vehicle is fully cloaked. A vehicle that is still cloaking or uncloaking is treated as visible, so it lays moving wakes and shows its idle wake normally.

The key defaults to `no`, which keeps the wakes of a cloaked vehicle visible. It affects only the moving wake from [`WakeAnim`](/keys/wakeanim/) or the global [`Wake`](/keys/wake/) and the idle wake from `IdleWakeAnim`. Splashes, breaking ice, and sinking ships still lay the global `Wake`. The key changes no cloaking or movement behavior.
