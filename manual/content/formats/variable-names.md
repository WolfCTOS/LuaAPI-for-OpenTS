---
format_id: variable-names
title: Trigger variables
summary: Names the scenario's global and local trigger variables and gives a local variable's starting value.
kind: file
source_files:
- code/scenario.h
- code/scenario.cpp
- code/enviro.cpp
- code/spawnerconfig.cpp
filenames:
- RULES.INI
- "<scenario>.INI"
related:
- type: format
  id: spawn-ini
- type: format
  id: launch-request
- type: system
  id: campaign-progression
- type: action
  id: TACTION_SET_GLOBAL
- type: action
  id: TACTION_SET_LOCAL
- type: event
  id: TEVENT_GLOBAL_SET
- type: event
  id: TEVENT_LOCAL_SET
---

A scenario has 500 global variables and 500 local variables, numbered `0` to `499`. Each holds a signed 32-bit integer. A value of `0` is clear, and any other value, positive or negative, is set.

## Names and starting values

The rules file names globals in its `[VariableNames]` section. Each entry is an index and a name:

```ini title="rules.ini"
[VariableNames]
0=BridgeDown
1=BonusObjective
```

A map names its locals in the same section. A local entry may also give its starting value after a comma:

```ini title="map file"
[VariableNames]
0=Counter,0
1=OptionalObjective,5
2=Penalty,-1
```

The index is the variable number. A local without a value starts at `0`. A local name is up to 39 bytes. An entry whose index is missing, not a whole number from `0` to `499`, or whose name is missing or longer than 39 bytes is skipped and written to the debug log. A malformed starting value also leaves the variable at `0` and is written to the debug log. The last entry for an index wins.

The game clears every local at the start of a scenario, then reads the map's `[VariableNames]`. Globals are cleared at scenario start too, except that a campaign carries all 500 global values into the next mission and a campaign launch file sets the globals it lists. [Campaign progression](/systems/campaign-progression/#what-survives-the-boundary) covers the handover.

## Reading and changing values

- [Global Set](/mapping/actions/taction-set-global/) and [Local Set](/mapping/actions/taction-set-local/) write `1`; Global Clear and Local Clear write `0`.
- [Global is set](/mapping/events/tevent-global-set/) and [Local is set](/mapping/events/tevent-local-set/) are satisfied for any nonzero value. The matching clear events are satisfied only at `0`.
- A number outside `0` to `499` changes no variable, and satisfies neither set nor clear events.
- A change in value restarts the elapsed-time and random-delay countdowns of triggers whose events name that variable.

## Launch files

In `SPAWN.INI`, `[GlobalFlags]` reads `GlobalFlag0` to `GlobalFlag499` as signed 32-bit values, with `yes` and `no` still accepted as `1` and `0`. [The client launch file](/formats/spawn-ini/#a-campaign-mission) covers the keys. A launch request carries the same values in `game.global_flags` and `game.global_values`, as [Launch request](/formats/launch-request/#a-play-request) describes.

## Saved games

A save stores all 500 global and all 500 local names and values, together with the carried-over campaign globals. Saves written before the variables were expanded are refused by the save version check; there is no conversion.
