# Building
Needs Linux, Python 3 with NumPy and Pillow, and [BlocksDS](https://blocksds.skylyrac.net) (built with 2.1.0).

    make            # dist/SpooderMoon.nds
    make test       # physics, mission and save tests, and the swinging bots, on the PC
    make emu        # build the headless melonDS test driver (needs CMake and a C++17 compiler)
    SPOODEMU=build/emu/spoodemu make play    # play the ROM for 40 seconds and measure it

If BlocksDS is not in `/opt/wonderful/thirdparty/blocksds/core`, add `BLOCKSDS=/your/path`.
`tools/emu/tour.py rom out emulator screens|save|nosave|issue1..issue4` photographs every menu, checks saving with and without a card, and completes each story issue. `save` needs dosfstools and mtools.
`make art` and `make sound` regenerate the drawings and audio; their results are committed, so an ordinary build does not need them.
