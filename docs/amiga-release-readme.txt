F/A-18 Interceptor - Amiga @VARIANT@ release @VERSION@

GAME DATA REQUIRED - NOT INCLUDED

This archive does NOT include fa18.adf or any original game disk image.
You must supply your own supported F/A-18 Interceptor ADF to play.

INSTALL

Extract the complete folder to a writable Amiga drive. Copy your supported
game disk image into that folder and name it fa18.adf, alongside the executables.
The game cannot start until you provide this file.
Use your existing Kickstart and Workbench installation.

Open an Amiga Shell and assign FA18: to the extracted folder, for example:

  Assign FA18: "Work:Games/FA18-@VERSION@-Amiga-@VARIANT@"

For WinUAE, you can instead mount the extracted folder as a writable directory
drive with volume name FA18 and boot priority -128. Boot your normal Workbench.

This archive targets @CPU@ / @VARIANT@.

  Game: Execute FA18:@START@
  Demo: Execute FA18:@DEMO@

For a modern accelerator with RTG, choose the RTG-020 ZIP (68020+).
It uses the compatible 68020 instruction set with no FPU requirement.
The 040 and 060 ZIPs target those CPUs. On PiStorm, Emu68's 68040 CPU
personality can launch the 060 builds as well.

The launchers set a 256 KiB stack and share the writable saves directory.
Keep your existing saves when upgrading. Ctrl-C exits to Workbench.

REQUIREMENTS

AmigaOS 3.0 or later and the correct accelerator support libraries for 040/060.
No FPU or AHI is required. Audio uses Paula and audio.device.
8 MiB Fast RAM has been checked; 16 MiB provides more headroom.
Code, game data, stack, assets and indexed render pages require Fast RAM.
Paula reserves a separate 1 MiB Chip RAM pool.

RTG requires Picasso96 (including VideoCore and uaegfx) or CyberGraphX
with a 320x200 or larger indexed or high-colour mode. The preferred mode
is 320x200, 8-bit; larger modes center an integer-scaled original raster.
RTG defaults to 60 Hz. For a 50 Hz RTG mode, append --display-hz 50
to the executable command in the launcher.

AGA requires an A1200/A4000-class AGA machine with a 040/060 and 2 MiB Chip RAM.
It also needs 128,000 bytes of Chip RAM for two screen buffers, in addition to
the Paula pool and Workbench resources. An RTG driver is not needed for AGA.

TIMING

All CPU variants target the full display cadence: PAL AGA 50 Hz, NTSC AGA
60 Hz, and RTG 60 Hz by default (50 Hz with --display-hz 50).
PAL game services and Paula music keep their independent 50 Hz clock.
When rendering falls behind, intermediate flight rasters are skipped so
simulation can catch up and Paula audio receives priority over stale pictures.
These are simulation/display targets; physical accelerator frame rates depend
on the machine and scene. Amiga rendering uses live frames without interpolation.

THIS RELEASE

The Amiga variants use the current typed game core with unprofiled GCC/LTO.
Includes the latest mission/runtime fixes and selectable-mission word table
repair. Shared submarine-effect code builds without wide-arithmetic CRT helpers.

Security clearance displays SECURITY CLEARANCE GRANTED and continues
automatically. No countercode or extra Return press is required.

Includes mission-menu prompt and missile launch audio fixes, HUD tracking,
indexed point rendering and repeated-demo guidance corrections.
The 040/060 half-refresh cap has been removed. Compiler choices are listed
in Manifest.json.
Fog remains CPU-heavy and is off by default.
Mission, demo, display, audio, input and save qualification is documented in
the source repository. Physical accelerator throughput still needs testing.

WINUAE AUDIO

If sound pops while using WinUAE's JIT, disable JIT and enable compatible CPU
emulation. The fast 68020 test with maximum CPU speed, JIT off, 48 kHz exact
sound, sinc interpolation and a 32768-byte sound buffer had clean audible
sound and nearly 60 fresh flight images per second.

CONTROLS AND DOCUMENTATION

Use the original game controls and manual. Graphics Options: 9, then 1 restores
original colours; 9, then 2 enables distance fog and altitude sky.
The recorded demo can be run using the matching demo launcher above.

Source, build instructions and validation notes:
https://github.com/retro-foundry/fa18-interceptor-decomp
https://github.com/retro-foundry/fa18-interceptor-decomp/blob/main/README-AMIGA.md
https://github.com/retro-foundry/fa18-interceptor-decomp/blob/main/docs/amiga-regression.md
https://github.com/retro-foundry/fa18-interceptor-decomp/blob/main/docs/amiga-qualification.md

SHA256SUMS lists only the packaged files; your own fa18.adf is not listed.
Manifest.json marks the game ADF as required and user-supplied, and identifies
each executable, its CPU/display target, rate, hash and build audits.
The AGA converter credit and public-domain notice are in Kalms-C2P-ReadMe.txt.

Support the project: https://www.patreon.com/c/retrofoundry
Discord: https://discord.gg/QjARJ67V9U
