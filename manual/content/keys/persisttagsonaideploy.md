---
key: PersistTagsOnAIDeploy
summary: Whether a computer house's vehicle keeps its trigger tag when it deploys into a structure.
see_also: ["DeploysInto", "UndeploysInto", "system:trigger-springing", Tag]
when_omitted:
  kind: value
  value: "no"
---

```ini title="rules.ini"
[General]
PersistTagsOnAIDeploy=yes
```

With `yes`, a vehicle owned by a computer house moves its tag to the structure it deploys into before it leaves its team. Triggers attached to that tag can then still fire from the structure.

With `no`, or when the key is omitted, the game transfers the vehicle's remaining tag to the structure after the team removal. A computer house's vehicle loses the tag that belongs to its team, so triggers on that tag no longer fire from the structure. Other tags on the vehicle, and every tag on a human player's vehicle, still move to the structure whatever this setting is.

A failed deployment leaves the vehicle in place with its tag. The structure takes over the vehicle's attachment to the tag, so the tag's attachment count stays correct and a semi-persistent tag still counts the structure as one holder. A saved game restores the tag's attachments and attachment counts, and the setting is part of the saved rules.
