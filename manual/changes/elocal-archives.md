---
title: Mount ELOCAL expansion archives
category: feature
release: 0.3.0
targets:
- type: format
  id: mix
  effect: changed
credit: [ZivDero]
---

The game now mounts `ELOCAL99.MIX` down to `ELOCAL00.MIX` at startup, after the `EXPAND` and `ECACHE` archives and before `TIBSUN.MIX`, `CACHE.MIX` and `LOCAL.MIX`. A mod can therefore override files in `LOCAL.MIX` by putting them in an `ELOCAL` archive, and a higher-numbered `ELOCAL` archive overrides a lower-numbered one. Missing `ELOCAL` archives are skipped.

The `ELOCAL` archives are mounted before the rules, art and AI files are read, so their effective contents take part in the lobby checksum and the start state check.
