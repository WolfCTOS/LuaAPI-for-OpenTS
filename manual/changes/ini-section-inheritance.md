---
title: Inherit INI section entries with $Inherits
category: feature
release: 0.3.0
targets:
- type: format
  id: ini-syntax
  effect: changed
credit: [ZivDero]
---

A section can now name parent sections with `$Inherits=ParentA,ParentB`, and a key missing from the child reads from the first parent that has a value, searching each parent's own parents before the next parent. A direct child value always wins, and a key missing at every level uses the reader's default. Missing parents, cycles and chains deeper than 32 sections end the search safely.

Inheritance applies to every `INIClass` read, including both `Get_String` overloads, the typed getters and `Is_Present(section, key)`. Section enumeration and saved files still contain only each section's own entries, so parent keys are not copied and `$Inherits` remains an ordinary entry of the child.
