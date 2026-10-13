# Kalms C2P

Unmodified sources from [Kalmalyzer/kalms-c2p](https://github.com/Kalmalyzer/kalms-c2p/tree/main/normal),
revision `d8ecf79a3325615305dd800ae7704b518e0d9dda`.
Mikael Kalms releases these routines into the public domain; the original
collection notice is preserved in `upstream-readme.txt`.

`c2p1x1_5_c5_060.s` is the dedicated 68060 converter used for original colours.
`c2p1x1_8_c5_040.s` is explicitly designed for both 68040 and 68060, and handles
the 256-colour fog palette. There is no eight-plane `_060` routine in `normal/`.
Both are assembled for 68060. The five-plane routine's compile-time geometry
is set to 320x200, with 8000 bytes per plane. The eight-plane routine receives
the same geometry at initialization. `kalms_c2p.h` adapts the register ABI to
vbcc without changing the upstream assembly.
