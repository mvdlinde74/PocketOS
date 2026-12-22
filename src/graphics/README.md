# Native graphics engines

Vendored source, not a build-time download. RASTA and KEHMRA keep their
independent upstream identities:

- RASTA: vincentteuben/rasta @ 624cc32cc7e5521e9ffc41d77cff378053fa0297
- KEHMRA: vincentteuben/kehmra @ 6f5e581 (see exact revision in PROVENANCE below)
- FENIX: Vincent Teuben's original 2024 Fenix3D engine, supplied by its author
  in `fenix-main (2).zip` (2025-10-29 archive entry timestamps).

Vincent explicitly authorized MIT publication of FENIX and RASTA source
and the selected original FENIX crown cube assets inside PocketOS.
KEHMRA retains its upstream MIT license and NOTICE. No other original
archive assets, build products or Tisnatos code are included.

RASTA and KEHMRA keep the original engine APIs inside the
`pocketos_graphics::native` namespace, to avoid ODR/linker collisions with
Spectacle’s independently pinned external logo library. The PocketOS build uses
the programmatic KEHMRA path kernel (no runtime SVG/XML parser or vector
font parser; optional parser source remains present, but full standalone
integration requires upstream dependencies and the separately licensed font asset). The shared RGB565 display adapter converts KEHMRA straight
RGBA into native RGB565, without allocating an RGBA framebuffer.
PocketGUI and the vendored engines now share the allocation-free RASTA
coverage/span kernel and KEHMRA finite-chord flattening kernel. UI clipping,
damage and compact-device policy stay in PocketOS. The original Spectacle
dependency pins remain independent; they are not replaced by this integration.

FENIX: adapted original transform, projection, barycentric
perspective-correct texture interpolation and flat shading. No Tisnatos or
platform calls, no heap or global depth state. An optional caller-owned depth
buffer supports overlapping triangles; depth-free mode is for culled convex
meshes or preordered geometry. Camera looks along +Z; faces crossing the
near plane are clipped in camera space with interpolated UVs and a fixed
four-vertex scratch polygon. Wholly hidden faces are rejected. Coverage is
resolved per row, so only covered pixels are visited. See
[FENIX scenes](../../doc/NATIVE_GRAPHICS.md#fenix-scenes) for camera, light,
shared depth and band rendering. The demo uses the
original model and texture and the original scene's Z-coordinate flip.

PROVENANCE: KEHMRA 6f5e5818b7938e3def1efd8a61552b5520e2b441
FENIX archive SHA256: 8c2296565b728cd1f18a5151ac41ddc050ba102cc2579c1351f66a7d8a49695d
