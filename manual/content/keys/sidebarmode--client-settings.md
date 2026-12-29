---
key: SidebarMode
scope: client-settings
label: Local sidebar layout override
see_also: ["system:sidebar"]
when_omitted:
  kind: computed
  note: Follows the rules' [General] SidebarMode, which is Classic when that key is absent.
---

```ini title="sun.ini"
[Options]
SidebarMode=Tabbed
```

This local setting overrides the mod's `[General] SidebarMode` in `rules.ini`. `Classic` forces the two-strip layout and `Tabbed` forces the four-category layout, whatever the rules say. The value is read without regard to case. Any other value selects Classic. When the key is absent, the rules' value is used.

The game reads the setting once at startup and no dialog offers it. [The Tabbed layout](/systems/sidebar/#tabbed-layout) describes the four categories and their ready marks.
