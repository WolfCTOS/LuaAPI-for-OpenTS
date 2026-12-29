---
key: UseBridgeHealth
scope: global-rules
label: Cumulative bridge health
summary: Makes bridge hits accumulate damage per bridge section instead of rolling against BridgeStrength.
see_also: [BridgeStrength, BridgeArmor, DestroyableBridges, IonCannonWarhead]
when_omitted:
  kind: value
  value: "no"
---

```ini title="rules.ini"
[CombatDamage]
UseBridgeHealth=yes
```

With `UseBridgeHealth=yes`, each eligible blast adds its damage to the bridge section it hits. When the section's accumulated damage reaches [`BridgeStrength`](/keys/bridgestrength/), one bridge state gives way and the counter returns to zero. Excess damage beyond that value is discarded, so one blast breaks at most one bridge state. The damage of each hit is scaled by [`BridgeArmor`](/keys/bridgearmor/) when that key names an armor class.

A hit is eligible under the same conditions as the random bridge damage: bridge destruction is on, the warhead sets [`Wall=yes`](/keys/wall/#scope-warheadtype), and a blast at an elevated bridge goes off near deck height. A low bridge section is the three-cell strip across its center line, and a high road or rail bridge section is its deck cell. Every cell a blast can hit on the same section shares one counter, and each counter is saved with the game and included in the game state checksum.

Because there is no roll to skip, [`IonCannonWarhead`](/keys/ioncannonwarhead/) adds its damage like any other warhead instead of breaking the span on the spot. A [`BridgeStrength`](/keys/bridgestrength/) value below 1 is treated as 1.

An engineer that enters a `BridgeRepairHut=yes` structure resets the counters of the connected bridge, and a damaged bridge that still stands offers the repair cursor. See [Repairing a bridge](/systems/capture/#repairing-a-bridge).

With the key omitted or set to `no`, each eligible blast rolls against `BridgeStrength` as before, and no bridge damage counters change.
