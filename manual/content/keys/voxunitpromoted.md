---
key: VoxUnitPromoted
summary: The EVA line played when one of the local player's objects is promoted to veteran or elite.
see_also: [UpgradeVeteranSound, UpgradeEliteSound, "system:veterancy", "system:eva-speech"]
when_omitted:
  kind: value
  value: none
---

The EVA line that plays when an object of a house the player controls is promoted to veteran or elite rank in an announced promotion. [Promotion feedback](/systems/veterancy/#promotion-feedback) lists which promotions are announced and which are done silently.

A unit being promoted from below rookie to rookie is never announced.

The value is an announcement name from [EVA.INI](/formats/eva-ini/). A historical speech file name such as `00-I076` or a legacy speech number is also accepted and stored as the matching announcement name. An unrecognized announcement name doesn't play anything.
