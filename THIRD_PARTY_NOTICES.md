# Third-party notices

This application is its own work, under the licence in `LICENSE`, with the
exceptions listed here. Most of them are distributed under the MIT License,
whose full text is reproduced below each entry, together with the copyright
line the work carries. One is not: the network that enlarges album covers,
which is under the BSD 3-Clause License. Each is described in its own entry.

Qt itself is used under the LGPL and is linked dynamically. It is not part of
this source tree. The Windows download does carry Qt's libraries, unchanged;
the licences of Qt and of what is in it are in the `licenses` folder beside
the program, and in `packaging/windows/licenses` here.

---

## Real-ESRGAN

**Used in:** `src/artwork/cover_network.bin`, which the application carries
and `src/artwork/cover_network.cpp` runs, to make a large album cover out of
the small one a player hands over.

**What was taken:** the numbers of the network `realesr-general-x4v3`,
rounded to half precision by `tools/make_cover_network.py` and otherwise as
published. The code that runs them, and what is done to the picture
afterwards, was written here.

**Upstream:** Real-ESRGAN by Xintao Wang and others,
https://github.com/xinntao/Real-ESRGAN, release v0.2.5.0.

```
BSD 3-Clause License

Copyright (c) 2021, Xintao Wang
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

---

## Simplex noise for GLSL

**Used in:** `src/view/shaders/ink_sim.frag`, where it sits inline above
`main`.

**What was taken:** the three-dimensional simplex noise function and the
permutation helpers it is built from. The code was adapted rather than
copied verbatim — it is reformatted to this project's style and reduced to
the one function needed — but it is the same algorithm and the same
arithmetic, so it is credited as taken.

**Upstream:** `webgl-noise`, by Ian McEwan (Ashima Arts) and Stefan
Gustavson.

```
Copyright (C) 2011 Ashima Arts. All rights reserved.
Copyright (C) 2011 Stefan Gustavson. All rights reserved.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

---

## Curl-noise particles

**Used in:** `src/view/ink_item.cpp` and the shaders beside it —
`ink_sim.frag`, `ink_draw.vert`, `ink_draw.frag`, `ink_wash.frag` and
`ink_show.frag` — which are what the Ink theme is drawn with.

**What was taken:** the method, in some detail. That particle positions and
velocities live in a floating-point texture advanced by a shader, with two
such textures taking turns being read and written so that nothing has to be
kept anywhere else; that what moves them is the curl of a noise field, which
has no sources or sinks and so keeps particles in strands rather than in
clumps and holes; and that the particles are drawn as soft additive sprites
whose positions the vertex shader reads back out of that texture. None of
the upstream code is in this tree — it is three.js and this is Qt, so there
was nothing to copy even had it been wanted — but the shape of the thing is
theirs and is credited as such.

The Particle Field theme's `src/view/shadertoy/field_sim.glsl` uses the
same idea, curl noise as the current particles drift on, in a shader of its
own.

**Upstream:** a curl-noise particle system by John Iacoviello.

```
Copyright (c) 2016 John Iacoviello

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

---

## web-audio-viz

**Used in:** `src/view/shadertoy/cover_lens.glsl`, the Cover Lens theme.

**What was taken:** an idea. Bars standing outwards round a circle, with
something in the middle of it, as in its Circular and Radial Bars modes.
Theirs are drawn on a 2D canvas; this is a shader of its own, with the
song's cover under a lens in the circle. No code.

**Upstream:** web-audio-viz by Webprofusion,
https://github.com/webprofusion/web-audio-viz.

```
Copyright (c) 2025 Webprofusion

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

---

## How loud a song is against itself

**Used in:** `src/view/shadertoy/field_sim.glsl` for Particle Field, and
`stage_sim.glsl` and `sound_sea_sim.glsl` beside it for Cover Lens, Silk,
Block Heart and Sound Sea, all written for this application under its own
licence.

**What was taken:** ideas, no code. That a level means loud or quiet only
against the song's own recent range, kept as a slow average and a slowly
decaying peak, as MilkDrop presets do with `bass_att`
(for example "Krash - cardiac rhythm", shipped with projectM) and as
FastLED's drop detector (https://fastled.io/docs/d9/d17/classfl_1_1audio_1_1detector_1_1_drop_detector.html)
measures against moving baselines; and that an envelope which rises at
once and falls over a beat reads as on the beat. Pixel Heart's filling
(`src/style/pixel_heart.cpp`) measures the same way, against the song's own
recent loudest.

---

## Spectrum's hills, falling marks and looks

**Used in:** `src/style/spectrum_bars.cpp` and
`src/view/spectrum_light_item.cpp`, written for this application under its
own licence.

**What was taken:** ideas, no code. That every bar stands at least a share
of the tallest bar near it, falling away with distance, which makes a row
of bars read as hills: the "Monstercat" smoothing offered by cava
(https://github.com/karlstav/cava, MIT, Copyright (c) 2015 Karl Stavestrand).
And that a bar's peak mark drops as a thing let go of does, slowly and then
faster, as the `gravity` option of audioMotion-analyzer
(https://github.com/hvianna/audioMotion-analyzer, AGPL-3.0) does. And, from the same project's options
`alphaBars`, `ledBars` and `lumiBars`: that a bar can be fainter the
quieter it is, can be a column of lamps, or can be a column whose
brightness rather than height follows the music -- which the Neon, LED
and Curtain looks are built on. Neither project's code was read for this
or used; the arithmetic here is this application's own.

---

## liquid-glass

**Used in:** `src/view/shaders/card_glass.frag`, the glass card.

**What was taken:** a look and its numbers. How its glass card is built up -- what is behind pulled in towards the middle near the rim, steeply at the edge and hardly at all a little way in, then lightly frosted, made half as vivid again and tinted a dark grey; light on the upper face; a shaded band and a ring inside the rim; a thin light on the rim, and a white line just inside the edge with a faint black one on it -- and the strengths it uses for them. Its glass is drawn by its own WebGL engine; this is a Qt shader of our own. No code.

**Upstream:** liquid-glass by Bilal Abdullah Gürşen, https://github.com/bilalgursen/liquid-glass.

```
Copyright (c) 2026 Bilal Abdullah Gürşen

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

---

## Ideas behind the cards and lyric layouts

**Used in:** `src/view/qml/Card*.qml` (the Lyric booklet, Aura, LED board,
Terminal, Pocket player, Photo booth, Brutalist and Newspaper cards) and `src/view/qml/lyricstyles/` (the
Depth, Spotlight, Subtitles, Two lines, Focus pull, Card stack, Chat,
Poster, Split-flap and Neon layouts).

**What was taken:** ideas only, and no code, text or pictures from any of
them. Everything here was written for this application, under its own
licence. The cards' sizes come from the real objects they are drawn after
(a CD's booklet, a pocket player, a photo-booth strip), not from anyone's design files.

- The lyric list whose lines move one after another, each a little after
  the one before, and blur the further they are from the line being sung:
  an idea seen in AMLL, applemusic-like-lyrics by Steve-xmh,
  https://github.com/Steve-xmh/applemusic-like-lyrics (AGPL-3.0). None of
  its code is used, which is why its licence does not reach this one.
- The background made of the album's own colours, blurred and slowly
  turning, behind the Aura card: an idea seen in beautiful-lyrics by
  surfbryce, https://github.com/surfbryce/beautiful-lyrics, which has no
  licence; the idea only.
- A player drawn in a terminal's panes, with a block-character spectrum:
  ideas seen in spotify-player by aome510,
  https://github.com/aome510/spotify-player (MIT), and spotatui by
  LargeModGames, https://github.com/LargeModGames/spotatui (MIT). No code.
- The LED board's round lamps and their dim unlit grid: the look of dot
  matrix displays in general, and of phones with a matrix of lamps on the
  back; no one's code or artwork.
- The Pocket player follows the look of the click-wheel music players of
  the late 2000s, drawn from their published measurements (61.8 by
  103.5 mm, a 2.5-inch screen, the wheel under it). It carries no maker's
  name, mark or artwork, and none of anyone's code or pictures.

## Jersey 10 and Micro 5 (fonts)

**Used in:** `src/view/qml/fonts/`, the faces the LED board card is lit in.

**What was taken:** the font files, unchanged and compiled into the
application. Both are under the SIL Open Font License 1.1, whose text is
beside them (`Jersey10-OFL.txt`, `Micro5-OFL.txt`): they may be bundled and
used freely, but not sold on their own.

**Upstream:** Jersey 10 and Micro 5, copyright 2023 The Soft Type Project
Authors, https://github.com/scfried/soft-type-jersey and
https://github.com/scfried/soft-type-micro, as published on Google Fonts.

## Caveat Brush (font)

**Used in:** `src/view/qml/fonts/`, the marker the Tape card's clear
cassette, the Zine card and the Cue screen are written in.

**What was taken:** the font file, unchanged and compiled into the
application. It is under the SIL Open Font License 1.1, whose text is beside
it (`CaveatBrush-OFL.txt`): it may be bundled and used freely, but not sold on
its own.

**Upstream:** Caveat Brush, copyright 2015 Google Inc., designed by Impallari
Type, https://github.com/google/fonts/tree/main/ofl/caveatbrush, as published
on Google Fonts.

## Poster and stage faces (fonts)

**Used in:** `src/view/qml/fonts/`, the faces the festival poster, marquee,
letterpress poster, jukebox, zine, psychedelic poster, 7-inch single and
sheet-music cards are set in.

**What was taken:** the font files, unchanged and compiled into the
application; each licence's text is beside its font. All may be bundled and
used freely, but not sold on their own.

- **Abril Fatface**, copyright 2011 TypeTogether, SIL OFL 1.1
  (`AbrilFatface-OFL.txt`).
- **Archivo Black**, copyright 2017 The Archivo Black Project Authors, SIL OFL
  1.1 (`ArchivoBlack-OFL.txt`).
- **Bungee**, copyright 2023 The Bungee Project Authors, SIL OFL 1.1
  (`Bungee-OFL.txt`).
- **Monoton**, copyright 2011 Vernon Adams, SIL OFL 1.1 (`Monoton-OFL.txt`).
- **Oswald**, copyright 2016 The Oswald Project Authors, SIL OFL 1.1
  (`Oswald-OFL.txt`), the variable font.
- **Playfair Display**, copyright 2017 The Playfair Display Project Authors,
  SIL OFL 1.1 with the Reserved Font Name "Playfair Display"
  (`PlayfairDisplay-OFL.txt`), the variable font, unmodified.
- **Shrikhand**, copyright 2015 Jonny Pinhorn, SIL OFL 1.1
  (`Shrikhand-OFL.txt`).
- **Space Mono**, copyright 2016 The Space Mono Project Authors, SIL OFL 1.1
  (`SpaceMono-OFL.txt`).
- **Special Elite**, by Astigmatic, Apache License 2.0
  (`SpecialElite-LICENSE.txt`).

**Upstream:** each as published on Google Fonts,
https://github.com/google/fonts (folders `ofl/` and `apache/`).

---

## Photographs in the documentation

**Used in:** the pictures of `docs/images`, as the wallpapers under the
looks. None of them is in the application.

**What was taken:** six photographs whose makers have given up their rights in
them under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). They
were made larger and cropped.

- Dunes in fog, https://www.rawpixel.com/image/3302593
- Rain on a window, https://www.rawpixel.com/image/5917899
- A wood in fog, https://www.rawpixel.com/image/5953283
- A sailing boat, by Negative Space, https://stocksnap.io/photo/sailbot-boat-80AGW3RWVH
- A sunset over water, by Patrick Fore, https://stocksnap.io/photo/sunset-dusk-9RLKBZC3YK
- A street at night, by Mary, https://stocksnap.io/photo/night-city-MIONYWYWGU

The album covers in the pictures and the lines of lyrics were made for them.
