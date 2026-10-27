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
file. A layer the file leaves out arrives whole at its defaults, which is why
`default.json` can list both layers and override nothing at all.

## The layers

| Layer | What it is |
| --- | --- |
| `background` | The dim area behind the words that makes them readable over any wallpaper. |
| `lyrics` | The box of words: where it sits, how big it is, how it moves. |

Room is left for effect layers later. The view draws the layers it recognises
and says so about the ones it does not, so a document written by a newer
version still shows lyrics.

## The properties

Rather than listing them here, where the list would go stale, ask the schema:
every property declares its type, range, default, label and which group of the
editor it belongs to. The groups are Position, Text, Colours, Animation and
Layout.

A few are worth a word:

- **`anchor`** places the box in the room left over once the margins and the
  desktop's icon columns are taken off. Nine values, from `topLeft` to
  `bottomRight`. `offsetX` and `offsetY` nudge it from there, as a fraction of
  that room, so a style keeps its proportions on a screen of another size.
- **`linesAbove` and `linesBelow`** are what the box is measured in. The box
  is exactly that many lines tall, and anything past its edge fades out over
  `edgeFadePx` rather than being cut off.
- **`safeArea*Px`** is room the words keep clear. The application raises these
  to cover the desktop's icon columns, so a theme can ask for more space kept
  clear and never for less.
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
