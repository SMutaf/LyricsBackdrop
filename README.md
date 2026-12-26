# LyricsBackdrop

Time-synced song lyrics rendered on your own desktop wallpaper, behind the
desktop icons.

When a track starts playing in any media player, LyricsBackdrop detects it,
fetches time-synced lyrics and scrolls them across the desktop background in
time with the music. The application runs quietly in the system tray and is
designed to do almost nothing while no lyric line is changing.

> Status: usable on Windows. Run `lyricsbackdrop`, play a song, and the
> lyrics appear on your wallpaper behind the desktop icons, with a tray icon
> and one window for everything there is to change. There is no installer yet,
> and the KDE plugin has been written but never run.

![The lyrics scrolling over a wallpaper](docs/images/lyrics-default.png)

The look is a style document: a layered scene described in JSON, which a
theme is a saved copy of. The same song with the words moved to the side, in
another colour, showing more of what is coming:

![The same lyrics on the left of the screen](docs/images/lyrics-sidebar.png)

> Both are the `view-preview` tool, which shows the view in a window. On the
> desktop the lyrics sit between your wallpaper and your icons, and the icons
> stay on top and clickable.

## Platforms

| Platform | Media detection | Wallpaper rendering |
| --- | --- | --- |
| Windows 10/11 | Global System Media Transport Controls | Window attached behind the desktop icons |
| Linux (KDE Plasma) | MPRIS over D-Bus | Plasma wallpaper plugin |

macOS is out of scope for now, but the architecture keeps it possible.

## Requirements

- A C++20 compiler
  - Windows: MSVC 2022 (Visual Studio 2022, "Desktop development with C++")
  - Linux: GCC 12+ or Clang 15+
- CMake 3.22 or newer
- Ninja
- Qt 6.5 or newer, with the modules `Core`, `Gui`, `Quick`, `Network`, `Sql`
  and `Test`, plus `DBus` on Linux
- Qt Shader Tools, optionally. With it, parts of the scene are drawn by
  shaders of their own; without it they are drawn the plainer way, which is
  also what happens at run time on a machine whose renderer cannot run them.
  The build says which of the two it has.

## Building

The project ships CMake presets, so the usual three commands are enough.

### Linux

Install the dependencies (Debian/Ubuntu example):

```sh
sudo apt install build-essential cmake ninja-build \
    qt6-base-dev qt6-declarative-dev libgl1-mesa-dev
```

Then build and test:

```sh
cmake --preset release
cmake --build --preset release
ctest --preset release
```

### Windows

Install Qt 6 with the Qt Online Installer (MSVC 2022 64-bit) and open a
"x64 Native Tools Command Prompt for VS 2022". Point CMake at the Qt
installation, for example:

```bat
set CMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64
cmake --preset release
cmake --build --preset release
ctest --preset release
```

The build adds Qt's `bin` directory to the test environment automatically, so
`ctest` works without copying any DLLs.

The built executable is written to `build/<preset>/bin`.

### Build options

| Option | Default | Meaning |
| --- | --- | --- |
| `LW_WARNINGS_AS_ERRORS` | `ON` | `-Wall -Wextra -Wpedantic -Werror`, `/W4 /WX` on MSVC |
| `LW_ENABLE_SANITIZERS` | `OFF` | AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang) |
| `LW_BUILD_TESTS` | `ON` | Build the Qt Test suite |
| `LW_BUILD_TOOLS` | `ON` | Build the developer debug tools in `tools/` |

Available presets: `debug`, `release` and `debug-asan` (Linux only, a Debug
build with both sanitizers enabled).

## Repository layout

```
cmake/          Shared CMake modules (warnings, sanitizers, module helper)
src/core        Models, interfaces, LRC parser, clock, sync engine, offsets
src/audio       Listening to the music: the transform, levels, beat, tempo
src/lyrics      Title normalizer, the lyrics sources, SQLite cache
src/classifier  Music vs. non-music classification, MusicBrainz client
src/notifications  Notification service and sinks
src/state       Lyrics state stream contract and transports
src/platform    Windows, Linux and KDE specific backends
src/artwork     Album covers made large, by a small neural network run on the processor
src/style       The style document: schema, layers, reactions, string physics
src/view        QML lyrics view, the scene items it draws with, and their shaders
src/app         Composition root, tray icon, settings
tests/          Qt Test suite, mirroring src/
tools/          Developer debug tools, not part of the application
themes/         Presets, as saved style documents in JSON
packaging/      Files an installed copy needs, such as the launcher entry
docs/           Architecture, packaging and the KDE plugin
```

`core` and `lyrics` never include platform headers; CMake selects exactly one
platform backend per build.

## Running it

```
build\debug\bin\lyricsbackdrop.exe
```

It puts an icon in the tray and nothing else. Play something and the lyrics
appear on the desktop. The tray menu opens the full screen, makes a picture to
share, hides and shows the lyrics, opens the window, and quits.

There is one window, and everything a person can change is in it. Down the
left is what there is to change, in two groups: **Look**, which is the themes
and the categories of the style document, and **Settings**, which is the sync
offset, the players, the notifications, the display, the pictures to share and
the general housekeeping, and what the application is and is made of. A click on
the tray icon, or starting the application again, opens it at the screens. Two entries
of the tray's menu are other doors into the same room: **Change how the lyrics look**
opens it at the themes and **Settings** opens it at the settings.

A look section puts a live preview of your own wallpaper in the middle with
the controls for that category beside it. Your real desktop icons are drawn
over it, where they really are, so the words can be placed around the icons
you actually have; a switch under the preview puts them away. The box of
words can be dragged, and sized by the handles on its edges: across is how
wide it is, up and down is how many lines it holds. Every change is on the desktop
before the mouse is let go, and every one of them can be undone. A click on
something in the preview opens its settings, and a right-click brings the theme
to the front, sends it back, or deletes what was pressed; the Delete key does
the same to the lyrics, the card or the theme whose section is open. A settings
section is a page of its own, because there is nothing to preview about which
players to listen to.

With music in one program and a video in another, both open at once, the song
is taken from the one that is playing, and from the last one started when both
are. **Players** lists every one that is open or has been turned off, each with
a switch: one turned off is never followed, whatever it plays. A browser is one
player there, whichever site is playing in it, because that is all the system
says of it.

The words can be dragged around the preview, there are nine places to anchor
them to, and the colour of the current line can be taken from the album art of
whatever is playing.

**Lyric style** is how the words themselves are shown, chosen apart from the
theme, so any look can be drawn in any of them:

| Style | What it does |
| --- | --- |
| **List** | The lines scroll past with the current one held in place. |
| **Karaoke** | The current line fills in word by word as it is sung, with the next line underneath. |
| **Typewriter** | The line is typed out as it is sung, with an optional caret. |
| **Single line** | Only the current line, large and bold, as wide as the box will carry it. |
| **Word pop** | The words arrive one at a time, each with a small lift. |
| **Composition** | The line is set like a small poster, a few words carrying it. |
| **Fade** | One line at a time, arriving out of a blur and leaving in a fade. |

and so on: there are fifty-four. In twenty-two of them it is the words
themselves that move, each as it is sung, where the lyrics say when that is:

| Style | What the words do |
| --- | --- |
| **Messages** | The song is a conversation on a phone, each line a message. |
| **Impact** | Each is thrown at the screen, lands hard and knocks the others. |
| **Swell** | One block of capitals, in which the word being sung swells and the others give way. |
| **Dust** | They gather out of dust and go back to it. |
| **Carousel** | Each line is written round a drum, which turns to bring the word to the front. |
| **Borrow** | Each line is made of the letters of the one before it. |
| **Telescope** | Each grows out from under the last and pushes it up and back. |
| **Clothesline** | They are pegged out on a line. |
| **Sing-along** | The line fills with colour as it is sung, with the next one waiting small under it. |
| **Ribbon** | The whole song runs through the picture on one ribbon, in slow waves. |
| **Mural** | The whole song is painted on one wall seen at an angle, and the view moves down it. |
| **Ripple** | They float, and each new one sends a ring out through the others. |
| **Hinge** | They hang under the line by their first letters and swing up into it. |
| **Lens** | They turn on a drum behind a lens, which pulls the one being sung tall. |
| **Parting** | The line that was sung is cut along its middle, and the next one grows in the opening. |
| **Dial** | The lines stand round one another as on a dial, which turns to the word. |
| **Notifications** | Each line slides down onto a pile of notices. |
| **Drift** | They stand at different depths, and each comes forward as it is sung. |
| **Glide** | A few at a time sweep in from one side with a streak behind them. |
| **Balance** | Every row is a beam on its middle, and tips as a word lands on it. |
| **Sharpen** | The line is there from the start out of focus, and each comes into it as it is sung. |
| **Sketch** | Each rises into its place out of a blur. |

A mark in the corner of the card tells these from the rest. Few songs have the
time of every word, so each of them has a second way of moving, for a line of
which only the beginning is known: the line comes in whole and goes on moving
while it stands. Which of the two it is, is decided line by line, and a word's
time is never guessed. Each has a **Word by word** switch among its own settings,
under **Basics**: with it off that style is shown line by line and has no mark.

Each is a card showing your own look in that style, over the placeholder
song, so what a card shows is what choosing it does. Whatever the chosen style
has to be set appears under the cards, and nothing that belongs to another
one: the caret is offered while the words are being typed out and not
otherwise.

All of them use the same text settings: font, size, colours, alignment and the
box. Lyrics with no timestamps fall back to the list, because every other
style needs to know when each word is sung and a file without timestamps
cannot say.

A **card** shows its words its own way, not in the style chosen here: the
way the thing it is drawn from shows words. The film frame has subtitles, the
terminal types each line out, the booklet is a column of text, the neon card
lights its line as a sign, the newspaper sets it as a pull-quote. Choosing a lyric style while a card is up puts the words back on
the wallpaper in that style, and one undo brings the card back. **No lyrics**
is about the words on the wallpaper alone: a card up then stays as it is, with
its own words in it.

**Screens** are not on the wallpaper. Each of them takes the whole display,
over every window, and gives it to the song: a big line and very little else,
or a line beside the time, for a computer left playing across the room. Press
**F9** in any window to open the one you chose and again to close it, or use
**Full screen** in the tray menu. While one is open the left and right arrows
go through the others and Esc closes it. The key is changed in the window,
under **Screens**, and it can be none.

There are thirty-two. Twenty are only the line: **Belt**, **Gatefold**,
**Shadow**, **Statue**, **Kaleidoscope**, **Fish**, **Smoke**, **Titles**,
**Inside**, **Crowd**, **Cue**, **Bars**, **Arcs**, **Stripes**, **Eclipse**,
**Pool**, **Reed**, **Sky**, **Pull** and **Label**.
Four are loud, red and white and from edge to edge: **Blocks**, **Copy**,
**Spray** and **Chant**. Eight have the time too: **Side**, **Halves**,
**Flap**, **Desk**, **Cover**, **Ink**, **Night** and **Horizon**. When nobody
sings they show the song's name or the time.

All of them go by the word where the lyrics say when each is sung, every one in its
own way: on Flap the letters of a word turn over together, on Label it is pressed
into the tape. For most songs when a line begins is all that is known, and for those
the line comes in whole. The gallery has the same mark on them as on the lyric styles.
**Word by word**, beside the gallery, is there for each screen by itself: with it off
that one is shown line by line and has no mark.

**Titles** sets every line another way, as large as the display lets it be;
**Inside** has the next line waiting in a letter of this one and falls into it; and
in **Crowd** a full stand holds the words up on cards.

**Kaleidoscope** looks down a tube of three mirrors. A line slides in across the
middle, from the left or the right as chance has it, stands there and melts away
before the next one comes, and with each the tube is given a turn. Between the
mirrors is one of four things, chosen beside the gallery: **Petals**, **Glass**, the
**Cover** of the album through a cut stone, or **Marbling**, paint on water.

In **Fish** one swims about above the line, slowly, in and out of the light of four
lamps that wander, and the words are carried in and give way to it as things on water
do. It is cut from one of three things: **Leaves**, **Paper** or **Threads**. It is
also a theme, and then swims over the wallpaper and is lit by the part of it that it
is over.

**Smoke** bursts out of the lower left corner when a song begins, in one colour over
another, and is held back at once: from there on it flows by slowly behind the words
for as long as the song lasts. In the last seconds of the song it is drawn in again. A
song that is left in the middle takes its smoke with it before the next one brings
its own.

**Statue** has a figure from antiquity in the middle of an empty room, without a head
and made of nothing but leaves. The words come out from behind her, go round to the
front in an oval, stand there while they are sung, and go on round the other side and
behind her again; where one is in front of her it is in another colour. With every line
she turns a little: from side to side, which is **Sway**, all the way round, which is
**Turn**, or not at all, which is **Still**.

**Belt** and **Gatefold** have the album art on them, in one of four looks chosen
beside the gallery: **Cover**, the picture whole and no larger than it stays sharp,
a square one or the wide one of a video; **Record**, a record that turns with the
song and has the cover for its label; **Dots**, the cover printed large in two of
its own colours; and **Colours**, a ground made of its colours with the cover small
on it. See [Album covers](#album-covers) for where the picture comes from.

Statue, Kaleidoscope, Fish and Smoke come in sets of colours that go together: beside
the gallery is a box for each, five and the colours of the **Album**, and one press
changes them all. Smoke has **Ember**, **Night**, **Milk**, **Honey** and **Rose**, for
one. A kaleidoscope with the cover in it has the colours of the cover.

Most of the others can be drawn in other colours, each in its own: beside the gallery
are the colours of the one you chose, such as the lyrics, the clock, the
background, the lamps of Night or the tape of Label. The first swatch of each,
the small record, takes the colour from the album art and changes with the
song. Belt but for its band, Gatefold and the clock of Side do so from the
start. A colour you leave alone keeps away from the ones you choose, so that
the words can still be read. **Eclipse** is black or white, with a light of
any colour, and in Blocks, Chant and Halves the two colours change places with
every line unless you turn that off. Shadow, Titles, Inside, Arcs, Stripes,
Pool, Desk, Cover and Horizon are as they are. The digits of Cover are filled
with the colours of the album cover, melted, so that a small one does as well as
a large one.

The window is made when it is asked for and thrown away when it is closed, the
wallpaper behind it stops being drawn, and the display is kept on while a song
plays.

**Share a picture**, at the top of the window and in the tray menu, makes a
picture of what is on, to post or to send. Press **Ctrl+F9** in any window for
the same; the key is changed under **General**, and it can be none. It is of
the screen if one is open, of the card if one is up, and otherwise of the
wallpaper with its theme and its words.

It is not a photograph of the display, where a card is a few hundred pixels
wide. The look is drawn again for the picture, as large as the picture is: a
square of 2160 by 2160 pixels, an upright one of 1440 by 2560 for stories, or
a wide one of 2560 by 1440. The song stands still in it, and two arrows go to
the line before and the one after. What is in the picture is that line, with
the few around it where the look shows them.

Behind a card are the colours of the album, or your own wallpaper if you ask
for it, since what is on somebody's desktop is not always meant for others.
**Copy** puts the picture on the clipboard and **Save** into a folder of the
application's own among your pictures. It is sent nowhere: where it goes is
yours to choose. A cover that came small, as from a browser, is still the
softest thing in the picture, and the window says so.

**Spectrum** is a row of bars along the bottom of the screen, following what
is playing. It stands on the room the desktop leaves free, so it sits above
the taskbar wherever that is, and each bar measures itself against its own
recent loudest — which is what keeps the treble end moving as much as the bass
end and makes a quiet song fill the screen as much as a loud one — though
never a band with nothing but hiss in it, which is the one thing measuring
against yourself must not turn into a full bar. Bars rise quickly and fall
slowly, and a mark can be left at the top of each that falls on its own.

No bar stands still while the rest move. **Smoothness** pulls each one
towards the bars beside it, so an empty band moves with its surroundings
instead of freezing, and while something is playing a slow breath runs along
the whole row — far too small to be mistaken for a level, and gone the moment
the music stops.

The row fills the width it is given exactly: the first bar against one margin,
the last against the other, and nothing left over at either end. Anything from
sixteen to two hundred and fifty-six bars, ninety-six by default; how wide
each one is follows from that, with **gap** deciding how much of the room
between two of them is air. All of it is one piece of geometry handed to the
graphics card, so two hundred and fifty-six bars cost what ninety-six do.

There are four ways to draw it — soft bars with rounded tops, a stack of
blocks, a single line across the tops, or a dot at each. Each bar is drawn
full at the top and fading out towards the floor, with a soft reflection
under the row. The colours can be white, one of your own, a gradient across
the row, or borrowed from the wallpaper or the album art, with an optional
slow turn through the wheel. Bass can sit in the middle instead of at one
end.

**Ink** is a few hundred filaments carried about by a flow that curls,
drawn straight over your own wallpaper. There is no panel behind them:
between the strands you are looking at your wallpaper, and the strands are
added to it so nothing is ever darkened. A dense core keeps releasing new
bundles — a handful of filaments abreast, so they travel side by side and
read as one translucent ribbon. A beat lights the core, opens the whole
drawing outward and sends fresh bundles out of it, and they begin curling
at once. The bottom of the sound throws them and lights the core, the
middle sets how much the flow curls, and the top puts a fine shiver on the
strands and lifts how brightly they are drawn.

Every filament keeps the last few dozen places it has been, and what is
drawn is the line through them: a hair-thin polyline, sharp along its
length, thinning and fading towards its tail. Nothing is left on the screen
between frames, so there is no haze and no residue — only strands, and
clean wallpaper between them.

It also follows what the music is doing over seconds rather than only what
it is doing this instant, and it does it relative to the song rather than to
a meter, so a quietly mastered record reaches the top of its own range the
same way a loud one does. Through held, soft playing the flow slows, the
turns of it open out into long wavy strands, and the ink drifts gently home.
Through a swell the core draws in and brightens and the flow gathers speed
with it. On a drop — a sudden rise in both loudness and drumming, after
something quieter or building — the core flares and bundles shoot right
across the screen within a frame, and then start curling back. A big enough drop also lights a few of
the filaments already out on the paper, and they throw bundles of their own
from where they are for a second. Through an ordinary rhythmic passage it is
small bursts on the beats; and when the music pauses or stops, the ink is
drawn in over four seconds into a small cluster that goes on breathing for a
moment before the drawing stops — press play again and it bursts apart.

How loud the player is set does not change any of this. What a machine
captures is post-volume, so the level is tracked and taken out before
anything is measured, slowly enough that the song's own quiet and loud parts
survive.

When the music stops the ink does not freeze in mid-air. It is drawn back
towards the core over a couple of seconds, condenses into a soft cluster
that goes on breathing for a moment, and only then does drawing stop. Press
play and the cluster bursts apart again inside a second.

**Strands** turns the whole thing over: light ones added to the wallpaper,
which is the default, or dark ones laid over it, darkening the way ink
darkens paper. Neither puts a panel behind them. The colours are one of
your own, a soft palette, a gradient across the screen, or the album art's
or your wallpaper's, with an optional slow turn through the wheel.

**Filaments** is low, medium or high — two hundred and fifty-six, a
thousand or four thousand. Beside that there are density, how much a beat
throws, how much the flow curls, how fast the core wanders, and a depth
blur that can sit the faint strands behind the sharp ones, which is off by
default: the whole point of the strands is that they are hair thin and
clean.

Under **Advanced** are the numbers the flow is actually made of — filament
life, flow speed, how long a strand is, how wide its line is, how much its
tail tapers, how quickly a strand dims with distance from the core, how
many bundles are in use, how tightly a bundle holds together, and the size
of the curling, and whether a drop sets off a few smaller bursts from where
the ink already is. Two more say how eager the listening is about swells
and drops. There is also a beat meter that draws the beats it heard, the three
band levels and what it makes of the music over seconds, off unless you
want to see why something feels late. They all have good defaults and most people will
never open this, but what a flow looks like is the balance between them,
and that is a thing to be felt rather than argued about, so they are there
with the preview running beside them.

It needs a graphics device that can draw into a floating-point texture,
which is what keeping the filaments moving between frames requires. On one
that cannot, a still ink drawing is shown instead.

**Themes**, at the top of the same list, is a set of looks to start from. Each
card is the real view drawing that theme over your own wallpaper, so what a
card shows is what picking it does, and picking one is a single undo away.
A theme is one file, and one of your own can be put beside them: see
[themes/README.md](themes/README.md).

Starting it a second time opens the window of the copy already running.

Where the words go is yours to decide, icons and all: the lyrics are drawn
behind the desktop's icons, which stay where they are and stay clickable.
The box can be dragged and sized anywhere on the screen and stops only at
its edges. **Screen margin**, under Position, is where the anchors lay an
untouched box out from, not a wall. Your real icons are in the preview so
that you can see what you are placing the words around.

| Where things are kept | |
| --- | --- |
| Settings | the configuration directory, as `settings.json` |
| Lyrics cache | the application data directory, as `lyrics-cache.sqlite` |
| Log | beside the cache, rotated and kept for a few files |

Settings and the cache are deliberately apart: emptying the cache, which the
General page offers, can never touch a setting.

### Where the lyrics come from

From [LRCLIB](https://lrclib.net), a public API meant to be used this way,
with no key and no account. The application says who it is when it asks.

Timed words whose length matches the recording are preferred, then timed words
written for another recording of the song, then words with no timing at all.

Words that arrive with no timings are asked about again after a few days,
because services gain synced versions of songs they already had. What is
already cached is kept if the second look finds nothing better.

`--verbose` logs everything, including each request made.

### Album covers

Players hand over a small picture of the album, three hundred pixels across
from most of them and half that from a browser, which is soft as soon as a card
or a full screen shows it large. So the application makes a large one out of it: a small neural network,
which comes with the application, redraws it at four times the size. This
happens on your computer and out of that picture alone; no cover is searched
for or downloaded.

It takes about a second for each new cover, in the background and behind
everything else the computer is doing, and the small one is shown until then.
Nothing is made while something covers the desktop. Fine details are the
network's guess, so very small writing on a cover can come out a little
different from the printed one, and a cover from a browser comes out less sharp
than one from a player.

### Lyrics and copyright

Song lyrics are copyrighted works, owned by their writers and publishers.
This application holds none of them and gives none away:

- **None ship with it.** Not in the source, not in the themes, not in the
  installer. The screenshots and previews show placeholder lines.
- **They are fetched when you play a song.** The title and the artist of
  what is playing go to LRCLIB, and its answer is shown.
- **What is fetched stays on your computer, and not for long.** It is kept in
  the lyrics cache so that a song you are listening to is not asked for again
  and again, and nothing in the application uploads it or writes it out as
  text. A song not played for a week is deleted from it, words and all, and
  emptying the cache deletes everything at once.
- **A picture to share has the line you choose in it.** It is made when you ask
  for one, and only you send it anywhere. What a line of a song may be used for
  is for the law where you are to say, and not for this project.
- **LRCLIB is not this project's.** What it holds, and the right to hold it,
  is its own affair; this project has no licence from any publisher.

It is meant for showing you the words of what you are listening to, on your
own desktop. Anything beyond that -- showing them to an audience, putting
them in a recording, or using the application in something sold -- needs a
licence from the rights holders, typically through a licensed lyrics
provider, and is not something this project grants.

### Listening to the music

Effects that move with the music need to hear it, so the application can read
what the speakers are playing: on Windows through the audio engine's loopback
on the default output device, on Linux through the monitor of the default
sink. Never a microphone.

**The audio is analysed in memory and nothing else.** A few milliseconds of
sound at a time is measured for its levels, its beat and its spectrum, and
then dropped. Nothing is recorded, nothing is written to disk and nothing is
sent anywhere. What leaves the analysis is a handful of numbers.

Nothing is listened to until something needs it. The device is opened only
while a look that reacts is on screen, music is playing and the desktop can
be seen; pausing, silence, hiding the lyrics or anything covering the
desktop closes it again. A look that reacts is one whose theme or card moves
with the music; with no theme and any other card, no device is opened at all.

## Debug tools

`media-monitor` prints every event the platform media source reports, so the
detection side can be checked without any user interface:

Both are built into `build/<preset>/bin` and both take `--help`. Pass
`-DLW_BUILD_TOOLS=OFF` to leave them out of a build.

### lyrics-monitor

Runs the whole pipeline and prints the current lyric line as it changes,
along with whether each track was judged to be music and anything the
notification service decided to say about it. Start it, play a song, and the
lines should appear in time with the music.

```sh
build/debug/bin/lyrics-monitor
```

| Option | Meaning |
| --- | --- |
| `-p`, `--player <name>` | Follow one player only: an MPRIS bus name on Linux, the id of its application on Windows, such as `Spotify.exe`. |
| `--cache <path>` | Cache database to use. Defaults to the application data directory; `:memory:` throws it away on exit. |
| `--no-cache` | Ask the service every time. |
| `--no-musicbrainz` | Do not consult MusicBrainz about tracks the rules cannot settle; they stay `Uncertain`. |
| `--publish <socket>` | Also serve the state on a local socket, the way a view in another process receives it. |
| `--verbose` | Also print the backends' diagnostics, including every request made. |

### view-preview

Shows the lyrics view in an ordinary window, which is where it is developed
before there is a wallpaper to draw on.

```sh
build/debug/bin/view-preview                      # a placeholder song on a loop
build/debug/bin/view-preview --socket             # follow a running lyrics-monitor --publish
```

| Option | Meaning |
| --- | --- |
| `--socket <name>` | Follow a running application, exactly as the wallpaper plugin does. Without it a placeholder song plays on a loop. |
| `--theme <name\|path>` | A theme name from the theme directories, or a path to a JSON file. |
| `--list-themes` | Print the themes that can be found and exit. |
| `--wallpaper <path>` | Image to draw underneath, standing in for the user's wallpaper. |
| `--state <playing\|paused\|stopped>` | Playback state for the placeholder song, for checking the paused and idle looks. |
| `--desktop` | Put the view on the actual desktop, behind the icons, instead of in a window. Closing it puts the desktop back. |
| `--screenshot <path>` | Save a picture of the window and exit. |

### audio-probe

Prints what this machine is playing, as the analysis hears it: the levels,
the beat, the tempo and a row of bars for the spectrum. This is how the
listening is checked against real music rather than a test signal.

```
build\debug\bin\audio-probe.exe
```

| Option | Meaning |
| --- | --- |
| `--bins <count>` | How many frequency bands to print, up to 128. |
| `--pretend` | Use the invented beat the editor's preview uses and listen to nothing. |
| `--seconds <n>` | Stop after this long. |

### desktop-probe

Windows only. Reports how the desktop is arranged and what the wallpaper host
can see, and changes nothing. This is the first thing to run when the lyrics
do not appear on the desktop.

```
build\debug\bin\desktop-probe.exe
```

| Option | Meaning |
| --- | --- |
| `--dump` | Print the shell's windows as they actually are. Send this if attaching does not work on your machine. |
| `--watch` | Keep running and report wallpaper changes, Explorer restarts and anything covering the screen as they happen. |
| `--verbose` | Also print the platform code's own diagnostics. |

### media-monitor

Prints only what the media source reports, without touching the network.

```sh
build/debug/bin/media-monitor
```

| Option | Meaning |
| --- | --- |
| `-p`, `--player <name>` | As above. |
| `-q`, `--quiet` | Hide the backend's own diagnostics, such as which players were discovered. |

## KDE

On KDE the lyrics are a wallpaper you choose rather than a window the
application places, because the desktop belongs to the Plasma shell. See
[docs/kde-plugin.md](docs/kde-plugin.md) for installing and selecting it, and
for what it cannot do yet.

## How it works

[docs/architecture.md](docs/architecture.md) describes the shape of it and why
the seams are where they are: why the view is given nothing but a struct, why
the engine schedules instead of ticking, why the cache wraps the lyrics
sources rather than joining them, why the words live in a box of their own,
and what each platform does differently.

## Installing

```sh
cmake --preset release
cmake --build --preset release
cmake --install build/release --prefix /where/it/goes
```

There is no installer yet. [docs/packaging.md](docs/packaging.md) has the
steps for both platforms, and the three things that fail quietly if they are
left out of a package.

## Code style

The project uses `.clang-format` and `.clang-tidy` from the repository root.

```sh
clang-format -i $(git ls-files '*.cpp' '*.h')
clang-tidy -p build/debug $(git ls-files '*.cpp')
```

`clang-tidy` needs `compile_commands.json`, which CMake writes into the build
directory automatically.

## Roadmap

1. **Project scaffolding** — build system, layout, CI *(done)*
2. **Core contracts** — models, interfaces, clock *(done)*
3. **Windows media source** — system media session detection *(done)*
4. **Linux media source** — MPRIS over D-Bus with player selection *(done)*
5. **Core engine** — LRC parser, playback clock, sync engine *(done)*
6. **Lyrics provider** — title normalizer, LRCLIB, SQLite cache *(done)*
7. **Content classifier** — music detection, MusicBrainz check *(done)*
8. **Notification service** — status routing, tray, wallpaper and desktop notification sinks *(done)*
9. **Lyrics state stream** — view contract, in-process and socket transports *(done)*
10. **QML view** — scrolling lyrics, themes, readability layer *(done)*
11. **Windows wallpaper host** — the view on the desktop, behind the icons *(done)*
12. **KDE Plasma wallpaper plugin** — the view inside the desktop shell *(written, not yet run)*
13. **App layer** — tray icon, settings, first run, logging *(done)*
14. **Manual search and version picker** — *(done, then taken out: few would find it, and fewer need it)*
15. **Polish** — documentation and packaging notes *(done)*
16. **Several lyrics sources at once** — parallel lookup, best answer wins *(done)*
17. **Visual style editor** — the look as a layered document, edited live
    1. Document, schema, migration, the view rendering it, the bounded lyrics box *(done)*
    2. Editor window: category panel, live preview, generated controls, undo *(done)*
    3. Categories and controls: position, text, colours, animation, layout *(done)*
    4. Presets and themes: preset cards, saving, import and export *(done)*
18. **Audio-reactive scene editor** — effects that move with the music
    1. Audio capture and analysis: levels, beat, tempo, frequency bands *(done)*
    2. Scene elements and reactions: properties that follow the music *(done)*
    3. The first reacting theme, drawn and gated on what is playing *(done)*
    4. Lyric styles: word timing, seven ways to show the words, cards to pick one *(done)*
    5. Spectrum: a row of bars above the taskbar, each measuring itself *(done)*
    6. Shaders, with the plainer drawing kept as the fallback *(done)*
    7. Ink: filaments carried by a curling flow, simulated on the card *(done)*
    8. An editor for building scenes by hand — later

## License

LyricsBackdrop is released under the GNU GPL, version 3; see [LICENSE](LICENSE).

A few pieces of other people's work are used, all credited with their
licence text in [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES.md). All of them
are under the MIT License except **Real-ESRGAN**, the network that enlarges
album covers (`src/artwork/cover_network.bin`), by Xintao Wang and others, from
[xinntao/Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN), which is under
the BSD 3-Clause License.

Qt is used under the LGPL v3 and is linked dynamically.
