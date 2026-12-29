---
key: TextLabelBackgroundTransparency
scope: client-settings
label: Chat background transparency
see_also: [TextBackgroundColor, TextLabelOutline, "system:chat"]
when_omitted:
  kind: value
  value: "0"
---

`TextLabelBackgroundTransparency` sets how transparent the background behind the in-game message list and the line being typed is, as a percentage from `0` to `100`. `0` keeps the solid fill of [`TextBackgroundColor`](/keys/textbackgroundcolor/), which is the default. Values from `1` to `99` blend that color over the battlefield, with `50` leaving the background half opaque, and `100` draws no background. A value outside `0` to `100` is read as the nearer end.

[`TextBackgroundColor=0`](/keys/textbackgroundcolor/) also draws no background at any transparency, because zero selects no color. The background covers only the text of each label, including spaces, up to the width the label may use, so the rest of the battlefield stays visible. The setting is local and does not change which messages are sent, received, echoed or shown, or their UTF-8 text.

No dialog offers the setting. The game reads it at startup, and saving the options writes the current value to `[Options]` in `sun.ini`.

```ini title="sun.ini"
[Options]
TextBackgroundColor=12
TextLabelBackgroundTransparency=50
```
