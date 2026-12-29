---
key: ShowSuperWeaponTimers
summary: Allows eligible superweapon recharge timers to be drawn on the tactical view.
see_also: ["system:superweapons", ShowTimer, RechargeTime]
when_omitted:
  kind: value
  value: "yes"
---

`ShowSuperWeaponTimers=yes` allows the tactical view to draw timers for superweapon types whose [`ShowTimer`](/keys/showtimer/) is `yes`. Set it to `no` in `[AudioVisual]` of `rules.ini` to hide every superweapon timer. Neither `ShowTimer=yes` nor the [`ToggleSuperTimers`](/commands/togglesupertimers/) command can override `no`.

Tactical view timers are also hidden while the local toggle is off. [Tactical view timers](/systems/superweapons/#tactical-view-timers) covers which timers are shown and how they behave.

```ini title="rules.ini"
[AudioVisual]
ShowSuperWeaponTimers=no
```
