---
title: Mount GENERIC.MIX and ISOGEN.MIX at startup
category: feature
release: 0.3.0
targets:
- type: format
  id: mix
  effect: changed
credit:
- ZivDero
---

The game now mounts and caches `GENERIC.MIX` and `ISOGEN.MIX` at startup when they are present, in that order after `LOCAL.MIX` and before `CONQUER.MIX`, and releases them at shutdown. A mod can put assets shared by several theaters in one archive instead of keeping a copy in each theater's archive. Files these archives supply are found by the normal file lookup, so a rules file in either one is read and counted in the network rules checksum like one from any other archive.
