---
title: Draw a network game while its window is unfocused
category: fix
release: 0.3.0
targets: []
credit:
- ZivDero
---

In a network game, the view used to freeze as soon as the window lost the focus, even though the game kept running. A visible unfocused network window now keeps drawing the current game, without taking mouse or keyboard input. A minimized or hidden window stays undrawn, and solo and skirmish games keep their focus policy and do not draw while unfocused.
