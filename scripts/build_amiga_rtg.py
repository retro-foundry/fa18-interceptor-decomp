"""Build the native 68020+ RTG game into the shared Amiga directory."""
from build_amiga import AMIGA_RTG_VERSION, core_sources, main

if __name__ == '__main__':
    main('rtg')
