---
title: Accelerate software blitters with SIMD
category: performance
release: 0.3.0
targets: []
credit: [OpenTS contributors]
---

Sprites, effects and translucent overlays are now drawn with SSE2 or AVX2 software blitters when the processor supports them. The pixels are unchanged: transparent pixels, depth tests, alpha lighting and wrapped depth and alpha buffers produce the same colors and depth values as before. See [Software blitters](/internals/software-blitters/) for the enabled blitters and dispatch rules.
