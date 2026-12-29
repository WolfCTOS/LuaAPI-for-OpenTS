---
key: PauseRepairs
summary: Keeps a structure repair request while the owner cannot pay for its next step.
see_also: ["system:repair", ToolTips, AltToRally]
when_omitted:
  kind: value
  value: "no"
---

`PauseRepairs=yes` under `[Options]` in `sun.ini` keeps a structure's repair request when the owner cannot pay for the next step. No credits are spent while the step is unaffordable, and the repair continues when the owner can pay. At `no`, the repair ends on that step, as it does without the setting.

The game controls dialog has the same switch. Accepting the dialog saves the choice to `sun.ini`. A change made during a game is sent to every player and applies to the player's own house when that order runs; a change made from the main menu applies when the next scenario starts. Computer houses are not changed by the switch.

[Repair and healing](/systems/repair/) describes the repair tick, the paused indicator, and what stops a repair.
