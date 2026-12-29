---
title: Report screen capture success and failure on screen
category: fix
release: 0.3.0
targets:
- type: command
  id: ScreenCapture
  effect: changed
credit: [ZivDero]
---

A screen capture used to give no on-screen sign that it worked. A successful capture now shows `Screen capture saved: SCRN0000.png` on the tactical view for four seconds, naming the file without its folder. When the file cannot be written, `Screen capture failed` appears for four seconds instead, after any partial file is deleted.
