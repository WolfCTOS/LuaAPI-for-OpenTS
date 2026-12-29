---
key: SidebarMode
scope: global-rules
label: Sidebar layout
see_also: ["system:sidebar"]
when_omitted:
  kind: value
  value: "Classic"
---

```ini title="rules.ini"
[General]
SidebarMode=Tabbed
```

`SidebarMode` sets the default layout of the sidebar for every player of a mod. `Classic` gives the two side-by-side strips, and `Tabbed` gives the four-category layout with Structure, Infantry, Unit and Special tabs. The value is read without regard to case. Any other value, including an absent key, selects Classic.

A player's local `SidebarMode` under `[Options]` in `sun.ini` overrides this default. [The Tabbed layout](/systems/sidebar/#tabbed-layout) describes the categories, scrolled positions and ready marks.
