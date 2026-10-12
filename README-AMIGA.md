# F/A-18 Interceptor: Amiga RTG v0.9.0

This build runs F/A-18 Interceptor as an AmigaOS application. It opens an
exact 320x200, 256-colour RTG screen and keeps the original artwork at its
native size. World, cockpit, menus and HUD render directly into indexed RTG
pages. Paula audio uses `audio.device`; it does not require AHI or an FPU.

Support the project on [Patreon](https://www.patreon.com/c/retrofoundry).

## Requirements

- AmigaOS 3.0 or later.
- 68020 or faster. The build uses integer and fixed-point game and rendering
  code; no FPU is required.
- Picasso96/uaegfx or CyberGraphX, with an exact 320x200, 8-bit RTG mode
  enabled.
- At least 1 MiB of free Chip RAM for the bounded Paula sample buffers.
- Enough Fast RAM for the game, indexed RTG pages and loaded assets. The
  supplied A1200 WinUAE profile was tested with 16 MiB Fast RAM.
- A legally obtained, supported F/A-18 Interceptor game ADF.

## Prepare the game ADF

The ADF is not included. Place your supported disk image at:

```text
local/media/fa18.adf
```

The build verifies the disk before copying it to `build/amiga-rtg/fa18.adf`.
Use `--adf PATH` to select a different location. The known original
`FA-18 Interceptor (1988)(Electronic Arts).adf` is supported; the build rejects
unsupported, altered and overdump images rather than substituting game data.

## Build on the host

Install Python 3.10+, Clang, `lhafile`, vbcc with the `m68k-amigaos` target,
and an AmigaOS 3.x NDK. From this directory run:

```powershell
python scripts/build_amiga_rtg.py --vbcc-root C:/amiga-dev
```

The script downloads pinned CyberGraphX development headers into ignored build
storage, builds `FA18-RTG-0.9.0`, and creates `build/amiga-rtg/`. That directory also
contains the validated `fa18.adf`, `StartFA18`, `StartDemo`, a `saves` directory
and a concise Amiga-readable `ReadMe`.

To generate a separate WinUAE configuration from an existing Workbench RTG
profile:

```powershell
python scripts/build_amiga_rtg.py --vbcc-root C:/amiga-dev `
  --winuae-config "C:/path/to/A1200.uae" `
  --winuae-exe "C:/path/to/winuae64.exe"
```

This writes `FA18-A1200.uae` and `Launch-WinUAE.cmd` inside the build directory.
The source configuration remains unchanged.

## Run in Workbench or WinUAE

Mount `build/amiga-rtg` as a writable directory drive with an unused device
name, volume name `FA18`, and priority `-128`. Boot Workbench with RTG enabled,
open a Shell and run:

```text
Execute FA18:StartFA18
```

For the recorded demonstration, run `Execute FA18:StartDemo`. `Ctrl-C` exits.
`Launch-WinUAE.cmd` starts the generated WinUAE profile when one was requested.

Graphics Options uses `9`, then `2`, to enable distance fog and the altitude
sky. Use `9`, then `1`, to restore the original colours. Presentation targets
60 Hz while the original PAL game services and Paula audio remain at 50 Hz.
