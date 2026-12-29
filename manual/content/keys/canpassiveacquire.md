---
key: CanPassiveAcquire
summary: Lets an object of this type choose targets on its own while it moves, guards or guards an area.
see_also: ["system:target-selection", "NoAutoFire"]
when_omitted:
  kind: value
  value: "yes"
---

With `CanPassiveAcquire=no`, an object of this type does not choose targets on its own in the Move, Guard or Guard area mission. It still fires at a target given by a player order, a script or retaliation.

The same test requires a primary weapon, so an unarmed object never chooses targets on its own in these missions, even with `CanPassiveAcquire=yes`. An engineer owned by a human player also fails the test.

`NoAutoFire=yes` is a separate setting that stops every automatic target search of a human-owned object, including searches outside these three missions. `CanPassiveAcquire=no` applies to objects of any owner and leaves searches outside Move, Guard and Guard area alone.
