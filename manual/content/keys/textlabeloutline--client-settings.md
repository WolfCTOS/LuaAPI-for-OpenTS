---
key: TextLabelOutline
scope: client-settings
label: Chat text outline
see_also: [TextBackgroundColor, TextLabelBackgroundTransparency, "system:chat"]
when_omitted:
  kind: value
  value: "yes"
---

`TextLabelOutline=yes` draws the in-game message list and the line being typed with their black text outline, which is the default. `TextLabelOutline=no` removes the outline and any drop shadow from those labels, leaving only the colored glyphs.

The setting applies to every native label in the message list, including received, echoed and edited lines, and to the edit cursor when it is shown. It works whether or not a background is drawn. The setting is local and does not change which messages are shown or their UTF-8 text.

No dialog offers the setting. The game reads it at startup, and saving the options writes the current value to `[Options]` in `sun.ini`.

```ini title="sun.ini"
[Options]
TextLabelOutline=no
```
