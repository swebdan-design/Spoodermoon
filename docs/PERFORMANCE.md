# Performance
Measured by the ROM itself inside the melonDS core (interpreter, DS mode), 40 seconds of steered swinging in each mode. **Emulator timing is approximate and nothing here was measured on hardware.**

| | Standard | Little Hero | Limit |
|---|---|---|---|
| Frames per second | 60.0 | 60.0 | 60 |
| Main CPU, mean / 99% / worst | 31 / 58 / 84% | 29 / 54 / 65% | 100% |
| Polygons, most in a frame | 1023 | 919 | 2048 |
| Vertices, most in a frame | 3773 | 3388 | 6144 |

Buildings are pre-built display lists with a simpler distant version, culled by view and distance; fog hides the 205 m draw limit. No DSi features are used. The ROM is about 1.8 MB and is loaded whole, so nothing streams during play.
