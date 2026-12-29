<div align="center">

<img src="src/app/icon/lyricsbackdrop.svg" width="112" alt="">

# LyricsBackdrop

**Your wallpaper knows the words.**

LyricsBackdrop writes the song you are listening to on your desktop, behind your icons,
line by line as it is sung. Play it in any music app or in a browser tab.
There is nothing to connect and nobody to sign up with.

<table><tr><td align="center">
<h3>Download for Windows</h3>
<h2><a href="https://github.com/SMutaf/LyricsBackdrop/releases/latest/download/LyricsBackdrop-Setup.exe">LyricsBackdrop-Setup.exe</a></h2>
<p>25 MB, for Windows 10 and 11. Free and open source, with no account and no ads.</p>
</td></tr></table>

</div>

<picture>
  <source media="(prefers-reduced-motion: reduce)" srcset="docs/images/looks-still.jpg">
  <img src="docs/images/looks.webp" alt="Two screens side by side. A music player goes through five songs on one of them, and the other shows the words of each in another look: Swell, Gradient, Orb, Shadow and Smoke.">
</picture>

## Lyric styles

Fifty-four ways to show a line, over the wallpaper you already have. In twenty-two of
them it is the words themselves that move: they float, swell, swing on a hinge, gather
out of dust or get pegged out on a line, each one as it is sung.

<picture>
  <source media="(prefers-reduced-motion: reduce)" srcset="docs/images/lyric-styles-still.webp">
  <img src="docs/images/lyric-styles.webp" alt="Six lyric styles over six wallpapers: Ripple, Telescope, Clothesline, Hinge, Dust and Ransom note.">
</picture>

## Cards

Thirty-one things a song could have come on: a concert ticket, a newspaper, a polaroid, a
frame of film, a festival poster. Each takes its colours and its picture from the album
that is playing, and stands wherever you put it.

<img src="docs/images/cards.webp" alt="Eleven cards laid over one another: Gradient in the middle, and round it a festival poster, a slab of glass, a ticket, a palette print, a newspaper, a psychedelic poster, a polaroid, a wide frame of film, a terminal and a letterpress print.">

## Themes

Eleven scenes behind the words, and ten of them listen. The orb breathes with the bass,
the silk moves with the sound, the sea rolls with the low notes. The fish just swims.

<picture>
  <source media="(prefers-reduced-motion: reduce)" srcset="docs/images/themes-still.webp">
  <img src="docs/images/themes.webp" alt="Nine themes, each moving with a song: Orb, Silk, Fish, Sound Sea, Cover Lens, Block Heart, Particle Field, Spectrum device and Filaments.">
</picture>

## Screens

Press **F9** and the song takes the whole display. There are thirty-two of these, for the
evening the computer is left playing across the room, and the arrow keys go from one to
the next.

<picture>
  <source media="(prefers-reduced-motion: reduce)" srcset="docs/images/screens-still.webp">
  <img src="docs/images/screens.webp" alt="Ten full screens: Shadow and Smoke large, and Flap, Statue, Titles, Kaleidoscope, Cover, Crowd, Pool and Fish.">
</picture>

## Send a line to somebody

Press **Ctrl+F9** to make a picture of the line that is on. It is not a screenshot: the
look is drawn again at full size, up to 2160 by 2160 pixels, as a square, a wide picture
or an upright one for a story.

<p><img src="docs/images/share.webp" alt="Five upright pictures, each a line of a song in another screen: Shadow, Smoke, Titles, Kaleidoscope and Flap."></p>

<div align="center">

**[See every style, card, theme and screen](docs/gallery.md)**

</div>

## Download and install

<table><tr><td>
<h3><a href="https://github.com/SMutaf/LyricsBackdrop/releases/latest/download/LyricsBackdrop-Setup.exe">LyricsBackdrop-Setup.exe</a></h3>
<p>25 MB, for Windows 10 and 11</p>
</td></tr></table>

1. Download the file above and open it. It installs for you alone and asks for no
   administrator.
2. Play a song.
3. Look at your desktop. To change how it looks, click the icon beside the clock.

**Windows may say that it protected your PC.** It says so about any program whose maker
has not paid for a signature, and this one has not. Press **More info** and then **Run
anyway**. If you would rather check first, everything the program is made of is on this
page, and you can [build it yourself](docs/building.md).

When there is a newer version, the application tells you once and never installs anything
by itself.

## What it needs to know

- **The song.** Its title, artist, album and length go to [LRCLIB](https://lrclib.net), a
  free and open library of lyrics, to ask for the words. When it is not clear whether
  something is a song at all, its title and artist are looked up at
  [MusicBrainz](https://musicbrainz.org).
- **The sound.** Themes that move with the music hear what your speakers play, never the
  microphone. It is measured in memory and let go of. Nothing is recorded or sent.
- **A newer version.** GitHub is asked about once a day whether there is one. You can turn
  this off.
- **You.** Nothing. There is no account, no advertising and no tracking.

## Questions

**Which players does it work with?**
All that show what is playing in Windows' own media controls, which is nearly every music
app and browser. You can turn off the ones it should not listen to.

**A song has no words, or they come line by line.**
The words come from LRCLIB, where people add them. If a song is not there yet, you can add
it, and everybody gets it. Words that light up one at a time need the time of each word,
which few songs have so far; for the rest a line comes in whole. The application never
guesses.

**Will it slow my computer down?**
It draws only while something moves, and stops while a game or a full-screen video covers
the desktop. To save more, **Pause behind maximised windows** in the settings has it stop
behind those too.

**Whose are the lyrics?**
Their writers' and publishers'. None come with the application. The words of a song are
fetched when you play it, kept on your computer, and deleted a week after you last heard
it. [More about lyrics and copyright](docs/guide.md#lyrics-and-copyright).

## For the curious

- [The guide](docs/guide.md) goes through everything that can be changed.
- [Building it](docs/building.md) needs C++20, Qt 6 and CMake.
- [How it works](docs/architecture.md) says why it is made the way it is.
- [Making a theme](themes/README.md): a theme is one file.

## Licence

LyricsBackdrop is free software under the [GNU General Public License 3](LICENSE),
copyright 2026 Mutaf. You may change it and publish your own version if you keep
the author's name on it and publish its source under the same licence. The name and the logo
stay with this project, so your version needs its own. [All of the terms](COPYRIGHT.md).

What it uses of other people's work is listed in the
[third-party notices](THIRD_PARTY_NOTICES.md), along with where the photographs on this page
come from.

Every line of lyrics and every album cover in these pictures was made for them. The looks
are drawn by the application itself; the two screens they stand on at the top, and the music
player beside them, were drawn for this page.
