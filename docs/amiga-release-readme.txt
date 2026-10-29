F/A-18 Interceptor - Amiga release @VERSION@

GAME DATA REQUIRED - NOT INCLUDED

This archive does NOT include fa18.adf or any original game disk image.
You must supply your own supported F/A-18 Interceptor ADF to play.

INSTALL

Extract the complete folder to a writable Amiga drive. Copy your supported
game disk image into that folder and name it fa18.adf, alongside the executables.
The game cannot start until you provide this file.
Use your existing Kickstart and Workbench installation.

Open an Amiga Shell and assign FA18: to the extracted folder, for example:

  Assign FA18: "Work:Games/FA18-Interceptor-@VERSION@-Amiga"

For WinUAE, you can instead mount the extracted folder as a writable directory
drive with volume name FA18 and boot priority -128. Boot your normal Workbench.

Choose the launcher for your CPU and display:

  CPU      Display   Game                        Recorded demo
  68020+   RTG       Execute FA18:StartFA18        Execute FA18:StartDemo
  68040+   RTG       Execute FA18:StartRTG040      Execute FA18:StartDemoRTG040
  68060    RTG       Execute FA18:StartRTG060      Execute FA18:StartDemoRTG060
  68040+   AGA       Execute FA18:StartAGA040      Execute FA18:StartDemoAGA040
  68060    AGA       Execute FA18:StartAGA060      Execute FA18:StartDemoAGA060

The launchers set a 256 KiB stack and share the writable saves directory.
Keep your existing saves when upgrading. Ctrl-C exits to Workbench.

REQUIREMENTS

AmigaOS 3.0 or later and the correct accelerator support libraries for 040/060.
No FPU or AHI is required. Audio uses Paula and audio.device.
8 MiB Fast RAM has been checked; 16 MiB provides more headroom.
Code, game data, stack, assets and indexed render pages require Fast RAM.
Paula reserves a separate 1 MiB Chip RAM pool.

RTG requires Picasso96/uaegfx or CyberGraphX and an exact 320x200, 8-bit mode.
Use a 60 Hz RTG screen mode with the 040 or 060 executable.

AGA requires an A1200/A4000-class AGA machine with a 040/060 and 2 MiB Chip RAM.
It also needs 128,000 bytes of Chip RAM for two screen buffers, in addition to
the Paula pool and Workbench resources. An RTG driver is not needed for AGA.

TIMING

040 and 060: PAL AGA uses 25 Hz; NTSC AGA uses 30 Hz.
RTG/040 and RTG/060 use 30 Hz with a 60 Hz screen mode, including on PAL systems.
The legacy 68020 RTG executable uses 60 Hz.
PAL game services and Paula music keep their independent 50 Hz clock.
These are simulation/display targets; physical accelerator frame rates depend
on the machine and scene. Amiga rendering uses live frames without interpolation.

THIS RELEASE

All five variants use the current typed game core with unprofiled GCC/LTO.
Includes the latest mission/runtime fixes and selectable-mission word table
repair. Shared submarine-effect code builds without wide-arithmetic CRT helpers.

Security clearance displays SECURITY CLEARANCE GRANTED and continues
automatically. No countercode or extra Return press is required.

Includes the 25/30 Hz simulation and demo timing corrections, HUD tracking fixes,
indexed point rendering fix and repeated-demo guidance reset. Compiler choices
for each executable are listed in Manifest.json.
The typed reconstruction includes target layout/clock fixes and Fast RAM
placement/sorting fixes. Unprofiled GCC/LTO is the recommended compiler mode.
Recorded WinUAE results: RTG-040 about 29.5 fresh frames/s, RTG-060 36-37,
AGA 22-23. Those 060 figures used its previous 50/60 Hz policy, not this
release's 25/30 Hz policy, and are not new release throughput measurements.
Fog remains CPU-heavy and is off by default.
Mission, demo, display, audio, input and save qualification is documented in
the source repository. Physical accelerator throughput still needs testing.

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
