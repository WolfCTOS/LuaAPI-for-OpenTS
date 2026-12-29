---
title: Play VQA movies from loose files and search paths
category: fix
release: 0.3.0
targets:
- type: format
  id: vqa
  effect: changed
credit: [ZivDero]
---

The game used to play VQA movies only from MIX archives, so a loose `.VQA` file or a file in a configured search path passed the check that the movie exists but did not play. The game now opens every movie through the normal file search: a loose file or search-path file plays and takes precedence over an archive member of the same name, and a movie inside a cached archive plays too.

ZivDero is credited for the Vinifera VQA file lookup this follows.
