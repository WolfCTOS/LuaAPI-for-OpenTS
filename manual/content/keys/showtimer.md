---
key: ShowTimer
summary: Shows this superweapon's name and remaining recharge time on the tactical view.
see_also: ["system:superweapons", ShowSuperWeaponTimers, RechargeTime]
when_omitted:
  kind: value
  value: "no"
---

With `ShowTimer=yes`, every house that holds this superweapon gets a timer for it on the tactical view, showing the weapon's name and remaining time in the owner's color. Enemy timers are shown too, but a house whose country sets [`MultiplayPassive=yes`](/keys/multiplaypassive/) never gets one.

The timer still depends on [`ShowSuperWeaponTimers`](/keys/showsuperweapontimers/) in `[AudioVisual]` and the local [`ToggleSuperTimers`](/commands/togglesupertimers/) command. With either one off, a timer this key allows is hidden. [Tactical view timers](/systems/superweapons/#tactical-view-timers) covers the displayed states.

```ini title="rules.ini"
[IonCannonSpecial] ; example superweapon section
Type=IonCannon
ShowTimer=yes
```
