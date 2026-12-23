# Themes

A theme is a saved style document: one JSON file in this directory, no code.

The files here are the presets the application ships with, and they are also
compiled into the binary, so there is a card for each of them on a machine
where nothing was installed beside it. A theme you save from the style editor
goes to the `themes` directory inside your configuration directory, named
after what you called it.

The look is a scene made of layers. Each layer has typed properties, and the
property list lives in the schema in `src/style/property_schema.cpp` rather
than in any file here. That is what makes a theme small: it holds only the
properties it changes, everything else arrives at its default, and a property
added in a later version arrives at its default too rather than missing.

```json
{
    "schemaVersion": 1,
    "name": "Sidebar",

    "layers": [
        {
            "id": "background",
            "type": "background",
            "enabled": true,
            "properties": {
                "dimOpacity": 0.55
            }
        },
        {
            "id": "lyrics",
            "type": "lyrics",
            "enabled": true,
            "properties": {
                "anchor": "left",
                "textAlignment": "left",
                "widthFraction": 0.34,
                "fontSizePx": 28,
                "activeColor": "#ffe9a8"
            }
        }
    ]
}
```

The layers are drawn in the order they are listed, so the order belongs to the
file. Where one is among the words and their card is its own `stacking`:
`back` (behind both, unless it says otherwise), `middle` (between them) or
`front`. A layer the file leaves out arrives whole at its defaults, which is why
`default.json` can list both layers and override nothing at all.

## The layers

A layer is one element of the scene. Two of them are in every scene and
cannot be added twice; the rest are there because somebody added them.

| Layer | What it is |
| --- | --- |
| `background` | The dim area behind the words that makes them readable over any wallpaper. |
| `lyrics` | The box of words: where it sits, how big it is, how it moves. There is exactly one, and it cannot be removed. |
| `circle`, `ring`, `rectangle` | Shapes, placed and sized as fractions of the screen. |
| `path` | A drawn line, open or closed, optionally filled. Its `points` are pairs of fractions: `"0.2,0.5 0.5,0.4 0.8,0.5"`. |
| `image` | A picture from a file. |

Every drawn element has the same named properties where they make sense:
`x`, `y`, `rotation`, `color`, `opacity`, `blendMode` and `glow`. A second
element of the same kind is named after it with a number: `ring`, `ring-2`.

The layers are drawn in the order they are listed, and the view draws the
ones it recognises and says so about the ones it does not, so a document
written by a newer version still shows lyrics.

The preset **Three lines** is made of three `path` elements and nothing
else: each one a straight line of twenty-five points from one edge of the
screen to the other, with a `wobble` reaction on a different band and a
`hueShift` reaction on the bar. Nothing about it is a special case, so it
can be opened, read and changed like any other theme.

## Reactions

Any numeric property can follow the music. A reaction belongs to the element
it moves, so deleting that element takes its reactions with it.

```json
{
    "id": "circle",
    "type": "circle",
    "properties": { "radius": 0.1 },
    "reactions": [
        {
            "property": "radius",
            "source": "bass",
            "amount": 0.08,
            "attackMs": 30,
            "releaseMs": 400,
            "curve": "smooth"
        }
    ]
}
```

- **`source`** is one of `bass`, `mid`, `treble`, `beat`, `tempoPhase` or
  `bin`. A `bin` reaction also carries which band, as `"bin": 7`.
- **`amount`** is what is added at full strength. Negative is the same
  reaction the other way round, which is how something shrinks on the beat.
- **`attackMs` and `releaseMs`** are how quickly it reaches the music and how
  slowly it lets go. When the music stops, everything lets go.
- **`curve`** is `linear` or `smooth`.

Two reactions on one property add up, which is how anything more elaborate
is written. A reaction naming a property that does not exist is kept and
does nothing: the file may have been written by a newer version.

A path has three more properties for the wave that runs along it: `wobble`,
`wobbleWaves` and `wobbleSpeed`. The ends of an open path never move, so a
line across the screen stays attached to both sides.

## The properties

Rather than listing them here, where the list would go stale, ask the schema:
every property declares its type, range, default, label and which group of the
editor it belongs to. The groups are Position, Text, Colours, Animation and
Layout.

A few are worth a word:

- **`anchor`** places the box in the screen inset by `marginPx`. Nine values,
  from `topLeft` to `bottomRight`. `offsetX` and `offsetY` nudge it from
  there, as a fraction of that room, so a style keeps its proportions on a
  screen of another size. The nudge may take the box past the margin: the
  edge of the screen is the only place it stops.
- **`linesAbove` and `linesBelow`** are what the box is measured in. The box
  is exactly that many lines tall, and anything past its edge fades out over
  `edgeFadePx` rather than being cut off.
- **`transition`** is how a change of line happens: `none`, `fade`, `slide` or
  `scale`. Each one includes the one before it, so turning it down takes
  movement away a step at a time.
- **`easing`** is spelled the way Qt spells its curves, for example `OutCubic`
  or `InOutQuad`, because the view looks the curve up by that name.
- **`textEffect`** is how the words are kept apart from the wallpaper behind
  them: `none`, `shadow` or `outline`. `shadowColor` and `shadowOpacity` serve
  both; `shadowOffsetPx` is the shadow only.
- **`useAlbumArtColor`** draws the current line in a colour taken from the
  cover of whatever is playing, falling back to `activeColor` when there is no
  cover or no colour worth taking from it.

## Anything wrong with a file

A theme can be odd without being unusable. A property the schema does not
know is dropped, a value of the wrong type keeps its default, and a number
outside its range is brought back into it. Each of those is written to the log
rather than passed over in silence.

A file written by a newer schema version is read as far as it can be, so going
back a version shows lyrics rather than nothing.

## Where they are looked for

In order: the `themes` directory in your configuration directory, then one
beside the installed binary, then the one compiled into the application. A
theme you wrote wins over an installed one of the same name.

The editor shows them in that order too, your own last, under a heading of
their own. A file that does not name itself is named after the file, so a
theme somebody sent you is never called the same thing as everybody else's.

## Moving one between machines

**Export** writes the look being edited to wherever you say; **import** reads
such a file, uses it, and keeps a copy in your own themes directory so that it
is a card from then on. Both are plain JSON of the shape above, so a theme can
equally be written by hand or dropped into the directory while the application
is running: the editor reads them again every time it opens.

## Credits

A theme can say whose work is in it with a `credits` object at the top of
the file, beside `name`. The application does not read it; it is there so
that the credit travels with the file.

`deep_sea.json` uses it: its shader, `src/view/shadertoy/deep_sea.glsl`,
was created by [xbiogg](https://www.shadertoy.com/user/xbiogg) on Shadertoy
(2026-11-18), from [XBio](https://xbio.gg), and is under
[CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/).

`galaxy.json` too: its shader, `src/view/shadertoy/galaxy.glsl`, is
"Audio Reactive Galaxy", created by
[JelyMe314](https://www.shadertoy.com/user/JelyMe314) on Shadertoy
(2021-09-09) from CBS's Simplicity Galaxy, under
[CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/).

`orb.json` is written for this application, under its own licence. It has
four looks, chosen in its settings, each a shader of its own in
`src/view/shadertoy/`. Glass (`orb_glass.glsl`), which it comes with, is a
ball of smoked glass that bends the wallpaper behind it, with four sheets of
light inside that are each a graph of a quarter of the spectrum; Bubble
(`orb_bubble.glsl`) a soap bubble that rings when a drum strikes it and
throws off small ones; Metal (`orb_metal.glsl`) liquid metal with the
desktop mirrored on it; and Threads (`orb_threads.glsl`) a ball wound of
sixty-four threads, one to each bar of the spectrum, that shows the last
second of the song running round it. Each has a Buffer A of its own, `orb_<look>_sim.glsl`, and they share `orb_song.glsl`,
`orb_song_sim.glsl` and `orb_room.glsl`, which they put in with `#include`.
The look is
that of the glowing orbs of voice assistants and agents, such as the Orb in
[ElevenLabs UI](https://github.com/elevenlabs/ui) (MIT), and the idea of a
ball whose parts the spectrum pushes out is that of
[Phonon](https://github.com/nehasriva/phonon) (MIT); none of their code.

`cymatic_sand.json` is written for this application, under its own licence:
its shaders, `src/view/shadertoy/sand_sim.glsl` and
`src/view/shadertoy/sand.glsl`, take their method from the Chladni demo in
[Alexandru Dan's GPU particle gallery](https://github.com/danlex/particles)
and an idea from [Niko Dellic's Wavefield](https://github.com/niko-dellic/wavefield),
both MIT, and none of their code. The plate rings four figures at once,
each as hard as its part of the spectrum, an idea from
[rafiatasafi's Chladni](https://github.com/rafiatasafi/Chladni), and the
sand rolls back onto the crests in a quiet bar, as van Gerner et al. found
real sand does (Phys. Rev. E 82, 2010). See
[THIRD_PARTY_NOTICES](../THIRD_PARTY_NOTICES.md).

`particle_field.json` is written for this application too, under its own
licence: its shaders, `src/view/shadertoy/field_sim.glsl` and
`src/view/shadertoy/field.glsl`, keep a million particles in a Shadertoy
buffer (the layer's `particles` setting) and draw each as a point of light.
The idea -- particles on a slow current, and a force left in the field that
fades slowly -- is that of the
[Particle Field](https://livelywallpaper.net/wallpapers/particle-field/)
wallpaper in Lively Wallpaper's catalogue, whose code was not seen; the
current is curl noise, as in the curl-noise particles credited in
[THIRD_PARTY_NOTICES](../THIRD_PARTY_NOTICES.md).

`cover_lens.json`, `silk.json`, `spiral_galaxy.json`, `block_heart.json` and
`sound_sea.json` are written for this application, under its own licence,
with shaders of their own in `src/view/shadertoy/`. They are measured against
how loud each part of the song has itself lately been. Cover Lens, Spiral
Galaxy and Sound Sea take their colours from the song's cover, which a
Shadertoy layer is given as `iChannel3`; Silk and Block Heart have colours of
their own and take the cover's when told to, which a layer offers by having
`coverColours` among its `features`. All of them take a colour chosen instead:

- Cover Lens (`cover_lens.glsl`), the cover under a lens with the spectrum
  round it and the time gone by as a line between the two. Bars round a cover
  are the look of the
  [Circular Equalizer](https://livelywallpaper.net/wallpapers/circular-equalizer/)
  wallpaper in Lively Wallpaper's catalogue, whose code was not seen, and of
  the radial modes of
  [webprofusion's web-audio-viz](https://github.com/webprofusion/web-audio-viz)
  (MIT); see [THIRD_PARTY_NOTICES](../THIRD_PARTY_NOTICES.md).
- Silk (`silk.glsl`), four ribbons, each moved by its own part of the song.
- Spiral Galaxy (`spiral_sim.glsl`, `spiral.glsl`), the spectrum lying across
  its arms from the core out. It is not `galaxy.json`, whose shader is
  somebody else's under a licence of its own, and has nothing of it.
- Block Heart (`block_heart.glsl`), a pixel heart of keys that stand out as
  far as their part of the song is loud.
- Sound Sea (`sound_sea_sim.glsl`, `sound_sea.glsl`), rows of points running
  to the horizon, the nearest the sound now and each behind it a moment
  older. Its points are drawn as round dots, which a layer asks for by having
  `dots` among its `features`.

What the song is doing is worked out for the lens, the silk and the heart by
one Buffer A, `stage_sim.glsl`. Beside what Shadertoy gives, a shader
here is told what is round it in `lw_scene`: how far through the song it is,
how far down the screen the taskbar starts, and how light the wallpaper is,
each from nought to one.

`synthwave_horizon.json`, `ridgelines.json` and `retro_tv.json` are written
for this application, under its own licence, with shaders of their own in
`src/view/shadertoy/`:

- Synthwave Horizon (`synthwave.glsl`) takes the idea of mountains the
  music raises from [sunsetgrid](https://github.com/johnstoecker/sunsetgrid),
  which has no licence: the idea only.
- Ridgelines (`ridge_sim.glsl`, `ridge.glsl`) takes the idea of a song's
  spectrum as stacked ridgelines from
  [joy-divisions-cover-generation](https://github.com/0xekez/joy-divisions-cover-generation)
  (MIT), and no code.
- Retro TV (`retro_tv.glsl`) takes the idea of a television showing what is
  playing from the Music TV sample in
  [Lively's music wallpapers](https://github.com/rocksdanister/audio-visualizer-wallpaper)
  (MIT), and none of its code, model or textures. Its tube is drawn the
  way the [libretro CRT shader documentation](https://docs.libretro.com/shader/crt/)
  describes one, from the description and not from any of their code.

See [THIRD_PARTY_NOTICES](../THIRD_PARTY_NOTICES.md).

`spectrum.json` and `pixel_heart.json` are written for this application,
under its own licence, and are drawn by the application itself rather than
by a shader. Spectrum is drawn as light added to the wallpaper rather than
as paint over it, in one of four looks its `look` setting chooses: `neon`
(the default), `led`, `wave` and `curtain`; or as bars of coloured glass, lit
from inside, for `glass`; or `bars` for the plain bars.
That light fades with how loud each part of the song is, that a meter can
be a column of lamps, and that a bar can be a column of brightness rather
than height, are ideas from
[audioMotion-analyzer](https://github.com/hvianna/audioMotion-analyzer)'s
`alphaBars`, `ledBars` and `lumiBars`. Spectrum's bars stand as hills, each at least a share of the
tallest near it -- the "Monstercat" smoothing of
[cava](https://github.com/karlstav/cava) (MIT) -- and their marks drop as
under gravity, as in
[audioMotion-analyzer](https://github.com/hvianna/audioMotion-analyzer)
(AGPL-3.0); both ideas only, and none of either's code. Pixel Heart's
chequered shading and its swell in whole pixels are the ordinary habits of
pixel art, and it fills against the song's own recent loudest, as the beat
state credited below does. See [THIRD_PARTY_NOTICES](../THIRD_PARTY_NOTICES.md).
