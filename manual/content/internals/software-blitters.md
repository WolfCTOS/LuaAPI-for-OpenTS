---
title: Software blitters
summary: Scalar, SSE2 and AVX2 pixel blitters, their runtime dispatch, and the measurements behind each enabled kernel.
category: rendering-media
source_files:
  - code/blitsimd.h
  - code/blitblit.h
  - code/blit.cpp
  - code/blit.h
  - code/blitter.h
  - code/abuffer.h
  - code/zbuffer.h
---

The engine draws sprites, effects and translucent overlays with the `Blitter` classes in `code/blitblit.h`. `Bit_Blit` in `code/blit.cpp` calls each blitter once per scanline with the destination row, the 8-bit source row, the optional depth and alpha row pointers, the depth value `z_min`, and the lighting level. RLE shapes use the separate `RLEBlitter` classes in `code/rlerle.h`.

## Dispatch

The project builds with `/arch:SSE2`, and the minimum hardware documented in `docs/BUILDING.md` is SSE4.1, so SSE2 is available on every supported machine. The SIMD kernels live in `code/blitsimd.h` and are selected at run time through `BlitSimd::Blit_Get_Vector_Path`.

| Path | Detection | Selected when |
| --- | --- | --- |
| `BLIT_VECTOR_SCALAR` | None | Forced scalar, or when no SIMD kernel is available |
| `BLIT_VECTOR_SSE2` | On x64, always available. On x86, CPUID leaf 1 EDX bit 26. | Forced SSE2, or automatic selection without AVX2 |
| `BLIT_VECTOR_AVX2` | CPUID leaf 1 ECX bits 27 (OSXSAVE) and 28 (AVX), `XGETBV(0)` bits 1 and 2 set for XMM and YMM state, and CPUID leaf 7 EBX bit 5 (AVX2) | Forced AVX2, or automatic selection when supported |

`BlitSimd::Blit_Force_Vector_Path` overrides the path for tests and benchmarks; `BlitSimd::Blit_Get_Vector_Path` returns the effective path. A forced path that the processor does not support falls back to the best supported path: AVX2 to SSE2 to scalar. AVX2 functions are marked `noinline`, so the compiler cannot move their instructions into an SSE2 or scalar path.

## Kernels

The hicolor (`unsigned short`) instantiations of these blitters call the SIMD kernels; low-color (`unsigned char`) instantiations keep their scalar loops.

| Family | Enabled blitters | Scalar operation kept by the kernels |
| --- | --- | --- |
| Translate | `BlitPlainXlat`, `BlitPlainXlatAlpha`, `BlitPlainXlatZRead`, `BlitPlainXlatZReadWrite`, `BlitTransXlat`, `BlitTransXlatAlpha`, `BlitTransXlatAlphaZReadWrite`, `BlitTransXlatZRead`, `BlitTransXlatZReadWrite`, `BlitTransRemapXlat`, `BlitTransZRemapXlat`, `BlitTransZRemapXlatAlpha`, `BlitTransZRemapXlatAlphaZRead`, `BlitTransZRemapXlatAlphaZReadWrite`, `BlitTransZRemapXlatZRead`, `BlitTransZRemapXlatZReadWrite` | `dest[i] = TranslateTable[index]` where `index` is `color`, `remap[color]`, and with alpha lighting `| alpha_table[a_buff[i]]`; `color == 0` leaves the destination and depth unchanged |
| Translucent 25% | `BlitTransLucent25`, `BlitTransLucent25Alpha`, `BlitTransLucent25AlphaZRead`, `BlitTransLucent25AlphaZReadWrite`, `BlitTransLucent25ZRead`, `BlitTransLucent25ZReadWrite` | `qsrc = (v >> 2) & Mask`, `qdst = (d >> 2) & Mask`, `out = qdst + qsrc + qsrc + qsrc` |
| Translucent 50% | `BlitTransLucent50`, `BlitTransLucent50Alpha`, `BlitTransLucent50AlphaZRead`, `BlitTransLucent50AlphaZReadWrite`, `BlitTransLucent50ZRead`, `BlitTransLucent50ZReadWrite`, `BlitTranslucent50NonzeroAlpha` | `qsrc = (v >> 1) & Mask`, `qdst = (d >> 1) & Mask`, `out = qdst + qsrc`; `NonzeroAlpha` blends only where the alpha entry is nonzero |
| Translucent 75% | `BlitTransLucent75`, `BlitTransLucent75Alpha`, `BlitTransLucent75AlphaZRead`, `BlitTransLucent75AlphaZReadWrite`, `BlitTransLucent75ZRead`, `BlitTransLucent75ZReadWrite`, `BlitTranslucent75NonzeroAlpha` | `qsrc = (v >> 2) & Mask`, `qdst = (d >> 2) & Mask`, `out = qdst + qdst + qdst + qsrc`; `NonzeroAlpha` blends only where the alpha entry is nonzero |
| Darken | `BlitTransDarken`, `BlitTransDarkenZRead`, `BlitTransDarkenZReadWrite` | `dest[i] = (dest[i] >> 1) & Mask` where the source pixel is nonzero |

All kernels use integer operations only. Depth tests are the strict `z_min < z_buff[i]` comparison, and a passing pixel that draws writes `z_buff[i] = z_min`, except `BlitPlainXlatZReadWrite`, which keeps its existing `(unsigned char)z_min` write. Transparent pixels and pixels that fail the depth test leave the destination and depth unchanged, while the depth and alpha pointers still advance for every pixel.

The depth and alpha buffers are rings. A kernel splits its run at `DepthBuffer->Get_Buffer_End()` and `AlphaBuffer->Get_Buffer_End()`, then folds the pointer with `Blit_Wrap_Z_Buffer` or `Blit_Wrap_A_Buffer` before continuing. A vector never reads or writes across a ring boundary, and a pixel's alpha and depth indices stay aligned after a wrap. Vector loads and stores are unaligned, and the scalar tail handles lengths that are not a multiple of 8 (SSE2) or 16 (AVX2). Runs shorter than 8 pixels take the scalar loop, and an AVX2 run shorter than 16 pixels uses the SSE2 kernel.

These blitters keep their scalar loops:

- `BlitPlain` uses `memcpy` and `memmove`.
- `BlitTrans` is a same-format transparent copy outside the hicolor sprite path.
- `BlitTransXlatAlphaZRead` measured between `0.97x` and `1.08x` of scalar across runs, so it keeps scalar.
- `BlitDarken` measured `0.98x` of scalar.
- `BlitTranslucent50ZeroAlpha` and `BlitTranslucent75ZeroAlpha` measured between `0.85x` and `1.05x` of scalar when most of the alpha buffer is clear, so they keep the loop that skips those pixels.
- `BlitTransXlatWriteAlpha`, `BlitTransXlatMultWriteAlpha` and `BlitTranslucentWriteAlpha` write the alpha buffer or deconstruct and rebuild RGB channels, and are left scalar.
- `BlitTransRemapDest` is a low-color destination remap.
- The `*Warp` blitters read the destination at `warp_offset` while walking the destination row, so their sequential read-modify-write order stays scalar.
- All `RLEBlitter` classes in `code/rlerle.h` stay scalar because the pixel stream is run-length encoded.

## Verification

`tests/blit/blitsimdtest.cpp`, registered in CTest as `blitsimd`, needs no game data. It compares the scalar path against SSE2 and AVX2 for every enabled hicolor blitter, for lengths 0 through 47, destination and source offsets, depth values including 0, 65534 and 65535, and depth and alpha rings that wrap at different points. It also checks that transparent pixels and pixels with `z_buff[i] == z_min` keep both the destination and depth values.

`tests/blit/blitsimdbench.cpp` builds as the `BlitSimdBench` target and is not registered with CTest. With the source row 25% transparent, a 1024-pixel width and a one-pixel destination offset, it runs 1000 warm-up calls, then 7 trials of 10000 calls for each forced path and reports the best trial in nanoseconds per pixel. The Release Win32 MSVC 19.44.35207 run on an Intel Core i3-1005G1 reported:

| Blitter | Scalar ns/px | SSE2 ns/px | AVX2 ns/px | SSE2 speedup | AVX2 speedup |
| --- | ---: | ---: | ---: | ---: | ---: |
| BlitPlainXlat | 2.889 | 1.281 | 0.979 | 2.25 | 2.95 |
| BlitPlainXlatAlpha | 3.453 | 2.364 | 2.167 | 1.46 | 1.59 |
| BlitPlainXlatZRead | 3.075 | 1.506 | 1.121 | 2.04 | 2.74 |
| BlitPlainXlatZReadWrite | 3.369 | 1.533 | 1.116 | 2.20 | 3.02 |
| BlitTransXlat | 2.342 | 1.313 | 1.268 | 1.78 | 1.85 |
| BlitTransXlatAlpha | 3.272 | 2.540 | 2.399 | 1.29 | 1.36 |
| BlitTransXlatAlphaZRead (scalar only) | 1.477 | 1.555 | 1.659 | 0.95 | 0.89 |
| BlitTransXlatAlphaZReadWrite | 4.712 | 2.723 | 2.528 | 1.73 | 1.86 |
| BlitTransXlatZRead | 3.136 | 1.758 | 1.407 | 1.78 | 2.23 |
| BlitTransXlatZReadWrite | 3.302 | 1.696 | 1.399 | 1.95 | 2.36 |
| BlitTransRemapXlat | 3.753 | 1.638 | 1.523 | 2.29 | 2.46 |
| BlitTransZRemapXlat | 3.713 | 1.629 | 1.482 | 2.28 | 2.51 |
| BlitTransZRemapXlatAlpha | 3.658 | 3.367 | 3.479 | 1.09 | 1.05 |
| BlitTransZRemapXlatAlphaZRead | 4.791 | 3.602 | 3.426 | 1.33 | 1.40 |
| BlitTransZRemapXlatAlphaZReadWrite | 5.185 | 3.487 | 3.371 | 1.49 | 1.54 |
| BlitTransZRemapXlatZRead | 3.362 | 1.900 | 1.568 | 1.77 | 2.14 |
| BlitTransZRemapXlatZReadWrite | 3.494 | 1.846 | 1.663 | 1.89 | 2.10 |
| BlitTransDarken | 1.351 | 0.257 | 0.147 | 5.26 | 9.22 |
| BlitTransDarkenZRead | 3.085 | 0.550 | 0.315 | 5.61 | 9.80 |
| BlitTransDarkenZReadWrite | 3.116 | 0.609 | 0.269 | 5.12 | 11.58 |
| BlitDarken (scalar only) | 0.092 | 0.091 | 0.088 | 1.01 | 1.05 |
| BlitTransLucent50 | 1.884 | 1.554 | 1.404 | 1.21 | 1.34 |
| BlitTransLucent50Alpha | 3.801 | 2.612 | 2.467 | 1.46 | 1.54 |
| BlitTransLucent50AlphaZRead | 4.923 | 2.828 | 2.645 | 1.74 | 1.86 |
| BlitTransLucent50AlphaZReadWrite | 5.395 | 2.885 | 2.616 | 1.87 | 2.06 |
| BlitTransLucent50ZRead | 3.747 | 1.886 | 1.510 | 1.99 | 2.48 |
| BlitTransLucent50ZReadWrite | 3.831 | 1.836 | 1.527 | 2.09 | 2.51 |
| BlitTranslucent50NonzeroAlpha | 2.990 | 1.635 | 1.457 | 1.83 | 2.05 |
| BlitTranslucent50ZeroAlpha (scalar only) | 1.318 | 1.336 | 1.304 | 0.99 | 1.01 |
| BlitTransLucent25 | 2.054 | 1.529 | 1.433 | 1.34 | 1.43 |
| BlitTransLucent25Alpha | 3.867 | 2.612 | 2.496 | 1.48 | 1.55 |
| BlitTransLucent25AlphaZRead | 5.068 | 2.741 | 2.578 | 1.85 | 1.97 |
| BlitTransLucent25AlphaZReadWrite | 5.392 | 2.937 | 2.597 | 1.84 | 2.08 |
| BlitTransLucent25ZRead | 3.756 | 1.796 | 1.516 | 2.09 | 2.48 |
| BlitTransLucent25ZReadWrite | 3.859 | 1.781 | 1.492 | 2.17 | 2.59 |
| BlitTransLucent75 | 2.690 | 1.581 | 1.399 | 1.70 | 1.92 |
| BlitTransLucent75Alpha | 4.443 | 2.611 | 2.430 | 1.70 | 1.83 |
| BlitTransLucent75AlphaZRead | 5.049 | 2.794 | 2.577 | 1.81 | 1.96 |
| BlitTransLucent75AlphaZReadWrite | 5.548 | 2.884 | 2.574 | 1.92 | 2.16 |
| BlitTransLucent75ZRead | 3.922 | 1.818 | 1.495 | 2.16 | 2.62 |
| BlitTransLucent75ZReadWrite | 4.243 | 1.783 | 1.485 | 2.38 | 2.86 |
| BlitTranslucent75NonzeroAlpha | 3.600 | 1.712 | 1.501 | 2.10 | 2.40 |
| BlitTranslucent75ZeroAlpha (scalar only) | 1.373 | 1.394 | 1.439 | 0.98 | 0.95 |

The scalar-only rows execute the scalar loop for every forced path, so their speedups vary around 1.00 between runs. Every enabled row measured a gain on both SSE2 and AVX2.
