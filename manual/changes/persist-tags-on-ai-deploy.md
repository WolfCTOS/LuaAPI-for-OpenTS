---
title: Keep a computer vehicle's tag when it deploys
category: feature
release: 0.3.0
targets:
- type: key
  id: PersistTagsOnAIDeploy
  effect: added
- type: system
  id: trigger-springing
  effect: changed
- type: format
  id: save-games
  effect: changed
credit: [ZivDero]
---

`PersistTagsOnAIDeploy=yes` in the `[General]` section of `rules.ini` moves a computer house's vehicle tag to the structure it deploys into before the vehicle leaves its team, so triggers attached to that tag can still fire from the structure. With `no` or no key, the vehicle loses its team tag as before. Human vehicles and failed deployments keep their tags either way.
