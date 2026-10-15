# Kalms C2P

Unmodified sources from [Kalmalyzer/kalms-c2p](https://github.com/Kalmalyzer/kalms-c2p/tree/main/normal),
revision `d8ecf79a3325615305dd800ae7704b518e0d9dda`.
Mikael Kalms releases these routines into the public domain; the original
collection notice is preserved in `upstream-readme.txt`.

`c2p1x1_5_c5_060.s` is the dedicated 68060 converter used for original colours.
`c2p1x1_8_c5_040.s` is explicitly designed for both 68040 and 68060, and handles
the 256-colour fog palette. There is no eight-plane `_060` routine in `normal/`.
The 060 build assembles both for 68060. The five-plane routine's compile-time geometry
is set to 320x200, with 8000 bytes per plane. The eight-plane routine receives
the same geometry at initialization. `kalms_c2p.h` adapts the register ABI to
vbcc without changing the upstream assembly.

The 040 build uses `c2p1x1_6_c5_040.s` for original colours (indices 0..31
leave the sixth plane zero), and `c2p1x1_8_c5_040.s` for fog, assembled for
68040. The six-plane initializer changes d5; `c2p_040_init_adapter.s` supplies
a stack ABI entry that preserves d3/d5, keeping vbcc's saved registers intact.
This adapter is local integration code; all four upstream converter sources
remain unmodified at the revision above.

`c2p1x1_4_c5_gen.s`, from the same revision, handles any base image whose
complete byte range contains only indices 0..15. A full range check selects
it; other base images retain the CPU-specific converter above. The backend
tracks the plane count written to each back buffer and clears stale higher
planes when changing to a lower depth. The eight-plane screen and 128,000-byte
Chip display allocation remain the same. The upstream four-plane file is
unmodified; its public-domain notice is the collection notice above.
