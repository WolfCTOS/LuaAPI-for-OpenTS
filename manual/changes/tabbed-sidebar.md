---
title: Add an optional four-category Tabbed sidebar
category: feature
release: 0.3.0
targets:
- type: key
  id: SidebarMode
  effect: added
- type: system
  id: sidebar
  effect: changed
credit: [OpenTS contributors]
---

`SidebarMode=Tabbed` under `[General]` in `rules.ini` switches the sidebar from the Classic two-strip layout to four tabs: Structure, Infantry, Unit and Special. Each tab keeps its own clamped scroll position, empty tabs are disabled, and a building or super weapon becoming ready marks its tab without switching to it. A player can override the mod's choice with `SidebarMode` under `[Options]` in `sun.ini`; an absent or invalid value falls back to Classic.
