---
key: SimulateWhileUnfocused
summary: Keeps a campaign or skirmish running while another program has the focus.
see_also: [ToolTips, AltToRally]
when_omitted:
  kind: value
  value: "no"
---

By default, a campaign or skirmish pauses when its window loses the focus and resumes when the window gets the focus back. The pause does not count toward the play time that the score screen and the diplomacy screen show. `SimulateWhileUnfocused=yes` keeps the game and its play time running instead.

With `SimulateWhileUnfocused=yes`, a campaign or skirmish that runs without the focus plays no sound, takes no input and does not redraw the view. The simulation continues: production finishes, harvesters keep working and computer players keep playing.

The setting does not affect network games, which always keep running without the focus. A network game whose window is unfocused but visible keeps drawing its view without taking input. A minimized or hidden window does not draw.

The game reads the setting only at startup.
