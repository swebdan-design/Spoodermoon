# Art and music
All drawings are vector art written in code (`tools/asset_conversion/alfred.py`, `comic.py`) and rasterised with Chromium. No image model was used. Alfred was drawn by eye from a private reference: high forehead, clipped sides, a curl that won't lie down, dark almond eyes, rosy cheeks and a lopsided smile. **The photograph is not in this repository or in the ROM, and `.gitignore` blocks photo formats.**

| Replace this | With |
|---|---|
| `assets/comics/panel01..14.png` | Same size: 256x384 spans both screens, 320x208 pans on the top one |
| `assets/portraits/*.png` | 64x64 |
| `assets/ui/*.png` | Same size |
| `assets/audio/title.mod`, `city.mod`, `comic.mod` | Your own tracks as MOD, XM, S3M or IT with the same base name (delete the old file) |
| `assets/audio/*.wav` | Any mono WAV |

Then run `make`. The music in place now is a synthesised placeholder. 3D models are in `models.py`. Fonts are Bangers and Comic Neue, under the SIL Open Font Licence (`assets/fonts`).
