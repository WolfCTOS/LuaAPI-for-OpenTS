---
title: Show superweapon recharge timers on the tactical view
category: feature
release: 0.3.0
targets:
- type: key
  id: ShowTimer
  effect: added
- type: key
  id: ShowSuperWeaponTimers
  effect: added
- type: command
  id: ToggleSuperTimers
  effect: added
- type: system
  id: superweapons
  effect: changed
- type: format
  id: save-games
  effect: changed
credit: [CCHyper, tomsons26]
---

Superweapons can now show their name and remaining recharge time on the tactical view. Set `ShowTimer=yes` on a superweapon type in `rules.ini`; its timer appears for every non-passive house that holds it, including enemies, in the owner's color on a translucent dark background. `ShowSuperWeaponTimers=no` in `[AudioVisual]` hides all timers, and outside a campaign the `ToggleSuperTimers` command hides and restores them. The toggle has no effect in a campaign.

A timer whose weapon is ready flashes between the owner's color and white. Suspended and low-power weapons show their frozen remaining time. A weapon whose countdown is still at its full `RechargeTime`, such as one just granted or fired, is omitted until the countdown advances.

CCHyper and tomsons26 are credited for the Vinifera implementation this follows.
