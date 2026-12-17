# Third-party notices

This application is its own work, with the exceptions listed here. Most of
them are distributed under the MIT License, whose full text is reproduced
below each entry, together with the copyright line the work carries. Three are
not: the Deep Sea, Orb and Galaxy shaders, which are under Creative Commons
Attribution-NonCommercial-ShareAlike and are described in their own entries
at the end.

Qt itself is used under the LGPL and is linked dynamically; it is not
redistributed as part of this source tree and is not listed here.

---

## Simplex noise for GLSL

**Used in:** `src/view/shaders/ring.vert` and `src/view/shaders/ink_sim.frag`,
where it sits inline above `main` in each. The four-dimensional version, as
published, also comes inside the Orb shader (`src/view/shadertoy/orb.glsl`),
which took it with its own credit comment.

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

## Interactive Particles Music Visualizer

**Used in:** nothing, directly. No line of its code is in this tree.

**What was taken:** the approach. Reading it is what settled how the
particle ring is built — that the particles are laid out once and displaced
by noise in the vertex shader every frame, with nothing kept between frames,
rather than advanced through a pair of render targets; and that a handful of
audio bands driving a handful of uniforms is enough to make a ring answer
music.

It is listed because that is what was studied, and because being open about
where an idea came from costs nothing. Its licence is reproduced for the same
reason.

**Upstream:** a Codrops demo accompanying their article on the technique.

```
Copyright (c) 2009-2022 Codrops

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

## Chladni sand (GPU particle gallery)

**Used in:** `src/view/shadertoy/sand_sim.glsl`, which is what the Cymatic
Sand theme moves its sand with.

**What was taken:** the method. That sand on a Chladni plate is moved down
the slope of the plate's shape towards its nodal lines, with a random jolt
that keeps it from sticking anywhere else, and that the figure changes by
changing the plate's two mode numbers. The code here is not theirs: theirs
moves a list of particles in three.js, and this moves an amount of sand per
texel in a Shadertoy buffer, gathering what lands on each texel so that sand
is neither made nor lost.

**Upstream:** the Chladni demo in Alexandru Dan's GPU particle gallery,
https://github.com/danlex/particles.

```
Copyright (c) 2026 Alexandru DAN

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

## Wavefield

**Used in:** `src/view/shadertoy/sand_sim.glsl`.

**What was taken:** an idea. That the plate's figure is chosen from the
sound, so that more treble draws a finer figure. No code.

**Upstream:** Wavefield by Niko Dellic, https://github.com/niko-dellic/wavefield.

```
Copyright (c) 2026 Niko Dellic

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

## Chladni (rafiatasafi) and the inversion of Chladni patterns

**Used in:** `src/view/shadertoy/sand_sim.glsl`.

**What was taken:** two ideas, and no code. From rafiatasafi's Chladni
tuner, https://github.com/rafiatasafi/Chladni, which shows no licence:
that a plate's figures can be ordered by how many half-waves they have,
and that several sounding at once -- a chord -- are drawn by adding their
figures together. From van Gerner, van der Hoef, van der Meer and van der
Weele, "Inversion of Chladni patterns by tuning the vibrational
acceleration", Physical Review E 82, 012301 (2010): that sand only leaves
the plate for the nodal lines when the plate accelerates harder than
gravity, and below that rolls the other way, to the crests.

---

## web-audio-viz

**Used in:** `src/view/shadertoy/equalizer.glsl`, the Circular Equalizer
theme.

**What was taken:** an idea. Bars standing outwards round a circle, with
something in the middle of it, as in its Circular and Radial Bars modes.
Theirs are drawn on a 2D canvas; this is a shader of its own, with the
song's cover in the circle. No code.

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

## Deep Sea (Shadertoy shader)

**Used in:** `src/view/shadertoy/deep_sea.glsl`, which the Deep Sea theme
(`themes/deep_sea.json`) draws through its `shadertoy` layer.

**What was taken:** the whole shader, with its own header kept as it was,
changed in how it answers the music. Its flow ran on the song's time
multiplied by the music's level, so the picture jumped whenever the level
changed; it now flows at a steady pace and the music changes a little how
far it swirls. It reads the low end of the spectrum once a pixel, and it
answers the drums this application hands to a shader: a kick draws it in
and brings up its accent colour and veins, a snare and a hi-hat light the
veins. Since then it also reads what the music has been doing from a
buffer of this application's own (`beat_state.glsl`, GPL): its flow runs
faster on every kick, each kick sends a ring out from the middle, and its
veins are as bright as the song is far into its own loud part. The file
lists every change in its header.

**Upstream:** created by xbiogg on Shadertoy, 2026-11-18 —
<https://www.shadertoy.com/user/xbiogg> — from XBio, <https://xbio.gg>,
whose bio pages it is one of the backgrounds of.

**Licence:** Creative Commons Attribution-NonCommercial-ShareAlike 4.0
International (CC BY-NC-SA 4.0), as its Shadertoy page gives it —
<https://creativecommons.org/licenses/by-nc-sa/4.0/>. The shader's own
header gives version 3.0 of the same licence. Both ask for the same three
things.

This licence is not the MIT License and does not become one by being in this
repository. It covers that file, and anything made from it:

- **Attribution:** XBio and the link above go with it wherever it goes.
- **NonCommercial:** it may not be used for commercial purposes. A copy of
  this application sold, or shipped as part of something sold, must leave
  this shader (and the Deep Sea theme) out.
- **ShareAlike:** a changed version of the shader is shared under the same
  licence.

---

## Orb (Shadertoy shader)

**Used in:** `src/view/shadertoy/orb.glsl`, which the Orb theme
(`themes/orb.json`) draws through its `shadertoy` layer.

**What was taken:** the whole shader, changed. For speed, a ray that cannot
come near the sphere is sent to the background at once, and the readings
of the sound are taken once a pixel rather than at every step of the march.
A ray that runs out of steps before reaching the surface now counts as a
miss, which takes away the white specks the original left around the rim.
And it answers the drums this application hands to a shader: a kick swells
and pushes out the sphere and lights it up, a snare adds to the swell.
While the music is quiet, a ring of waves runs over its surface every few
seconds. And it gives how much of each pixel it covers as alpha,
with a soft edge, so it can sit on the wallpaper with no background of its
own. The file lists every change in its header. It reads the music's
spectrum through `iChannel0`, which is where this application puts it: the
bass swells the sphere and ripples it with noise. The lines crediting the
author, which came above the code, are the file's header comment. The
four-dimensional simplex noise inside it is Ian McEwan's (Ashima Arts),
under the MIT License; see the first entry in this file.

**Upstream:** created by hughsk on Shadertoy, 2015-03-02 —
<https://www.shadertoy.com/user/hughsk>

**Licence:** Creative Commons Attribution-NonCommercial-ShareAlike 4.0
International (CC BY-NC-SA 4.0) —
<https://creativecommons.org/licenses/by-nc-sa/4.0/>. The same three
conditions as the Deep Sea shader above: credit the author, use it for nothing
commercial, and share a changed version under the same licence.

---

## Audio Reactive Galaxy (Shadertoy shader)

**Used in:** `src/view/shadertoy/galaxy.glsl`, which the Galaxy theme
(`themes/galaxy.json`) draws through its `shadertoy` layer.

**What was taken:** the shader's two drifting fractal layers and its
stars. Changed: it reads what the music has been doing from a buffer of
this application's own (`beat_state.glsl`, GPL), so its drift surges on
the beat; it reads the spectrum in bands given in hertz; it colours both
layers from one palette under a soft shoulder rather than driving red,
green and blue from a band each; its fractal no longer jitters and it no
longer flares on a kick; and it gives its coverage as alpha, so the
wallpaper shows through, quieter by the desktop's icons and behind the
words, dithered. The file lists the changes in its header. It is a version of CBS's Simplicity Galaxy, which was inspired
by JoshP's Simplicity (<https://www.shadertoy.com/view/lslGWr>); its
comments also credit a formula from a Fractal Forums thread and star noise
from a GLSL Sandbox piece.

**Upstream:** "Audio Reactive Galaxy", created by JelyMe314 on Shadertoy,
2021-09-09 — <https://www.shadertoy.com/user/JelyMe314>

**Licence:** Creative Commons Attribution-NonCommercial-ShareAlike 4.0
International (CC BY-NC-SA 4.0) —
<https://creativecommons.org/licenses/by-nc-sa/4.0/>. The same three
conditions as the shaders above.

---

## The beat state shared by Deep Sea, Galaxy and Particle Field

**Used in:** `src/view/shadertoy/beat_state.glsl`, and the same reckoning
kept inside `src/view/shadertoy/field_sim.glsl` for Particle Field, both
written for this application under its own licence.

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

## Butterchurn

**Used in:** `src/view/shadertoy/flow_sim.glsl` and `src/view/shadertoy/flow.glsl`, the Milkdrop Flow theme.

**What was taken:** a method. MilkDrop's, which Butterchurn carries on in WebGL: every frame, the last frame read back a little zoomed, turned and warped, a little darker, and the sound drawn over it fresh. The warp, the colours and the shapes here are our own, and no MilkDrop preset is used. No code.

**Upstream:** Butterchurn by Jordan Berg, https://github.com/jberg/butterchurn.

```
Copyright (c) 2013-2018 Jordan Berg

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

## joy-divisions-cover-generation

**Used in:** `src/view/shadertoy/ridge_sim.glsl` and `src/view/shadertoy/ridge.glsl`, the Ridgelines theme.

**What was taken:** an idea. Drawing a song's spectrum over time as stacked ridgelines, each hiding the ones behind it, in the style of the well-known plot of a pulsar's signal. Theirs draws a still picture from a recording; this keeps the last few seconds in a Shadertoy buffer and draws them live. No code, and no album's name or art.

**Upstream:** joy-divisions-cover-generation by Zeke Medley, https://github.com/0xekez/joy-divisions-cover-generation.

```
Copyright (c) 2018 Zeke Medley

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

## Lively Wallpaper's music wallpapers

**Used in:** `src/view/shadertoy/retro_tv.glsl`, the Retro TV theme.

**What was taken:** an idea. A television in a room showing what is playing, as the Music TV sample does. Theirs is a 3D model ("Old TV" by visualdiscette, CC BY 4.0) in a three.js scene; none of it is used here -- the set, the room and the screen are drawn by the shader itself. No code, no model, no texture.

How the tube's picture is made up -- a beam that widens as it brightens, light caught in the glass, the stripes of the mask -- follows what the libretro documentation describes for its CRT shaders (https://docs.libretro.com/shader/crt/ and https://docs.libretro.com/shader/crt_royale/). That is a description read, not code: none of those shaders' code is used.

**Upstream:** audio-visualizer-wallpaper by Rocksdanister, https://github.com/rocksdanister/audio-visualizer-wallpaper.

```
Copyright (c) 2023 Rocksdanister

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

## sunsetgrid

**Used in:** `src/view/shadertoy/synthwave.glsl`, the Synthwave Horizon
theme.

**What was taken:** an idea only. An outrun scene -- grid, striped sun,
mountains -- whose mountains the music raises. The repository has no
licence, so nothing of it is used but that idea, and the look itself is
the common outrun style. No code.

**Upstream:** sunsetgrid by johnstoecker on GitHub,
https://github.com/johnstoecker/sunsetgrid.

## Ideas behind the cards and lyric layouts

**Used in:** `src/view/qml/Card*.qml` (the Cassette, Receipt, Lyric booklet,
Aura, LED board, Terminal, Pocket player, Holo card, Photo booth, Brutalist,
Hi-fi receiver and Newspaper cards) and `src/view/qml/lyricstyles/` (the
Depth, Spotlight, Subtitles, Two lines, Focus pull, Card stack, Chat,
Poster, Split-flap and Neon layouts).

**What was taken:** ideas only, and no code, text or pictures from any of
them. Everything here was written for this application, under its own
licence. The cards' sizes come from the real objects they are drawn after
(a compact cassette, an 80 mm till roll, a trading card, a photo-booth
strip), not from anyone's design files.

- The lyric list whose lines move one after another, each a little after
  the one before, and blur the further they are from the line being sung:
  an idea seen in AMLL, applemusic-like-lyrics by Steve-xmh,
  https://github.com/Steve-xmh/applemusic-like-lyrics (AGPL-3.0). None of
  its code is used, which is why its licence does not reach this one.
- The background made of the album's own colours, blurred and slowly
  turning, behind the Aura card: an idea seen in beautiful-lyrics by
  surfbryce, https://github.com/surfbryce/beautiful-lyrics, which has no
  licence; the idea only.
- A song set out as a till receipt: an idea seen in Receiptify by
  michellexliu, https://github.com/michellexliu/receiptify, which has no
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

## Unlabelled audio cassette (Wikimedia Commons)

**Used in:** `src/view/qml/images/cassette_shell.jpg`, the Cassette card's
shell.

**What was taken:** the picture, cropped to the cassette's edges. It is a
scan of a blank, unbranded compact cassette, given to the public domain by
its author under CC0 1.0, so it may be used for anything, without
conditions. The label, the turning hubs and the counter mark drawn over it
are this application's own.

**Upstream:** "Unlabelled audio cassette.jpg" by Ubcule, Wikimedia Commons,
https://commons.wikimedia.org/wiki/File:Unlabelled_audio_cassette.jpg
(CC0 1.0, https://creativecommons.org/publicdomain/zero/1.0/).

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

**Used in:** `src/view/qml/fonts/`, the marker the setlist card is written in.

**What was taken:** the font file, unchanged and compiled into the
application. It is under the SIL Open Font License 1.1, whose text is beside
it (`CaveatBrush-OFL.txt`): it may be bundled and used freely, but not sold on
its own.

**Upstream:** Caveat Brush, copyright 2015 Google Inc., designed by Impallari
Type, https://github.com/google/fonts/tree/main/ofl/caveatbrush, as published
on Google Fonts.

## Poster and stage faces (fonts)

**Used in:** `src/view/qml/fonts/`, the faces the festival poster, backstage
pass, marquee, letterpress poster, jukebox, zine, psychedelic poster,
7-inch single, VU meter and sheet-music cards are set in.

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
