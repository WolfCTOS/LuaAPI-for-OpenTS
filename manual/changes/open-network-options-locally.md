---
title: Open the in-game options menu without waiting for the network command delay
category: fix
release: 0.3.0
targets:
  - type: system
    id: network-synchronization
    effect: changed
credit:
  - ZivDero
  - CCHyper
---

In a game against other machines, the options menu used to open only after an `OPTIONS` command ran on a later scheduled frame, which waited for the network command delay. The options menu now opens on the player's machine at once, and the other players' games keep running. A request while another in-game menu is already pending is refused.

CCHyper is credited for the Vinifera change this follows.
