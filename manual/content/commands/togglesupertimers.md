---
command_id: ToggleSuperTimers
---

Shows or hides the superweapon recharge timers on the tactical view outside a campaign. Each press switches the local display between shown and hidden. In a campaign the command has no effect, so eligible timers stay shown.

The command only changes what this player sees. It cannot override [`ShowSuperWeaponTimers=no`](/keys/showsuperweapontimers/) in `[AudioVisual]` or a superweapon type whose [`ShowTimer`](/keys/showtimer/) is `no`; a timer those settings hide stays hidden.

The toggle starts shown at each match and is not saved with a game. It has no default key: bind it under `[Hotkey]` in [`KEYBOARD.INI`](/formats/keyboard-ini/):

```ini title="KEYBOARD.INI"
[Hotkey]
ToggleSuperTimers=119    ; F8
```

[The superweapon timers](/systems/superweapons/#tactical-view-timers) describes the timer states and flashing.
