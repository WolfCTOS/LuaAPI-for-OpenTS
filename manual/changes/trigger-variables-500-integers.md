---
title: Expand trigger variables to 500 signed integers
category: feature
release: 0.3.0
targets:
- type: format
  id: variable-names
  effect: added
- type: format
  id: spawn-ini
  effect: changed
- type: format
  id: launch-request
  effect: changed
- type: format
  id: save-games
  effect: changed
- type: action
  id: TACTION_SET_GLOBAL
  effect: changed
- type: action
  id: TACTION_CLEAR_GLOBAL
  effect: changed
- type: action
  id: TACTION_SET_LOCAL
  effect: changed
- type: action
  id: TACTION_CLEAR_LOCAL
  effect: changed
- type: event
  id: TEVENT_GLOBAL_SET
  effect: changed
- type: event
  id: TEVENT_GLOBAL_CLEAR
  effect: changed
- type: event
  id: TEVENT_LOCAL_SET
  effect: changed
- type: event
  id: TEVENT_LOCAL_CLEAR
  effect: changed
- type: mission
  id: TMISSION_SET_GLOBAL
  effect: changed
- type: mission
  id: TMISSION_CLEAR_GLOBAL
  effect: changed
- type: mission
  id: TMISSION_SET_LOCAL
  effect: changed
- type: mission
  id: TMISSION_CLEAR_LOCAL
  effect: changed
credit: [ZivDero]
---

Maps now have 500 global and 500 local trigger variables, numbered 0 to 499, and each holds a signed 32-bit integer. Zero is clear and any other value is set. A map's `[VariableNames]` local entry takes a signed starting value after the comma, and rules name globals in `[VariableNames]` as before. A missing or overlong name and an index outside 0 to 499 are refused; a malformed starting value reads as 0. The debugging output, debug log and trigger readers never copy more than the 40-byte name field.

The Global Set, Global Clear, Local Set and Local Clear actions and the matching team script missions still write 1 and 0. Global is set and Local is set accept any nonzero value; the clear events test for 0. An invalid index changes no variable and satisfies neither set nor clear events. The Alternate Next Scenario, Alternate Home Cell and elapsed-timer resets keep their behavior with nonzero values treated as set.

`SPAWN.INI` `[GlobalFlags]` accepts `GlobalFlag0` to `GlobalFlag499` as signed 32-bit integers, with `yes`/`no` still read as 1/0. The launch request carries non-1 values in the new `game.global_values` field. Global values still reset at scenario start and carry over between campaign missions.

The save layout now stores each variable as a 32-bit value. A save from an earlier build is refused by the version check; start a new game or mission to use this build.
