# Architecture

This describes how the application is put together and, more usefully, why it
is put together that way. The code says what happens; this says what the
alternatives were.

## The shape of it

Two things differ between desktops: how you find out what is playing, and how
you draw on the wallpaper. Everything in between — fetching lyrics, deciding
which line is current, deciding what to tell the user — is the same
everywhere.

So the platform-specific code is pushed to the two edges and nothing in the
middle is allowed to know about it.

```
   ┌──────────────┐                                   ┌───────────────┐
   │ media source │ ── what is playing ──┐             │ wallpaper host│
   │  (platform)  │                      │             │  (platform)   │
   └──────────────┘                      ▼             └───────┬───────┘
                              ┌─────────────────────┐          │ places
   ┌──────────────┐           │ playback clock      │          ▼
   │ lyrics       │ ── words ─▶ sync engine         │   ┌──────────────┐
   │ providers    │           │ → which line is now │   │ view  (QML)  │
   └──────────────┘           └──────────┬──────────┘   └──────▲───────┘
                                         │                     │
   ┌──────────────┐                      ▼                     │
   │ classifier   │ ─ is it music ─▶ ┌───────────────┐          │
   └──────────────┘                  │ state stream  │ ─────────┘
   ┌──────────────┐                  └───────────────┘
   │ notifications│ ─ what to say ──────────▲
   └──────────────┘                         │
                        the app layer builds and connects all of it
```

Each module is a library of its own, and CMake compiles exactly one platform
backend per build. `core` and `lyrics` never include a platform header; that
is not a convention but something the build enforces, because they are not
given one to include.

## Why these seams and not others

### The view knows only a struct

The view is given `LyricsState` and an interface to receive it through. It
knows nothing about media sessions, HTTP or timing.

That looks like over-separation until KDE: there the view cannot be in the
application at all. The desktop belongs to the Plasma shell, and the only way
onto it is a plugin the shell loads into its own process. The same view files
then have to work with the application at the other end of a socket.

So the stream has two transports behind one interface: a direct hand-over when
the view is in the process, and a local socket when it is not. A test asserts
that the sequence of signals a view receives is **identical** either way,
apart from the snapshot that arrives first on connecting. That test is the
reason the seam can be trusted rather than merely claimed.

### The engine schedules, it does not tick

The obvious way to follow a song is to check the position every frame. This
application runs all day, so it does the opposite: it finds the current line
by binary search, works out when the next one is due, and sleeps until then
with a single shot timer. Between two lines it does nothing at all.

The timer only wakes the engine. The line is always recomputed from the clock
rather than stepped forward, so a wake-up that arrives late lands on the right
line instead of one behind.

Anything that invalidates the calculation cancels the timer and schedules
again: a pause, a seek, a fresh position sample, a changed offset, new lyrics.

### Positions are extrapolated, not polled

Media sources report a position together with the monotonic timestamp at which
it was valid. From those two numbers the position follows for free.

The age of a sample is accounted for before it is compared against the
estimate, so a sample that took 400 ms to arrive is not mistaken for 400 ms of
drift. Disagreement beyond a second is a seek and the estimate jumps;
anything smaller is drift and a quarter of it is taken out per sample, which
converges in a few samples without the estimate ever twitching.

Wall-clock time is never used for any of this. It jumps when the system clock
is adjusted, and a song does not.

### Sources are asked together, not in turn

No one source has everything, and the one that answers first is not the one
with the best answer. Asked in turn, the slowest acceptable answer decides how
long a lookup takes and a merely quick source wins over a better one behind
it.

So every source is asked at once and the answers are graded: timed words whose
length fits the recording, then timed words written for some other recording
of it, then words with no timing at all. The best grade ends the lookup
immediately, because nothing still in flight could beat it. Otherwise the best
answer within the deadline is used, and a source still out at that point is
simply left behind.

Two sources that answer equally well are settled by the order they were added,
not by which was quicker. Otherwise the same song would show different words
on different days, and nobody would be able to tell why.

The grading lives in one small function with no network in it, which is what
makes "which answer is better" a question with a test rather than an opinion
buried in a callback.

Today there is one source, LRCLIB, and with nothing beside it the deadline does
not apply: it is there so that one slow source cannot hold back another, and
cutting a lone one short would only lose what its second try was about to find.

### Nothing found is not the same as nobody looked

This distinction runs through the whole lyrics path, and it is the one that
decides whether the application quietly stops working.

The cache records what it is told. If a lookup reports "no lyrics exist", that
record stands for a week. So the only thing allowed to say it is a lookup
where **every** source managed to look and none of them had anything. One
source down, or one still out at the deadline, and the answer is a failure
instead — nothing is recorded and the next play tries again.

### The cache wraps the sources rather than joining them

The cache is not one of the lyrics sources. It wraps them all, because only a
wrapper can do both halves of the job: answer a lookup before it is made, and
record what came back.

It also records that **nothing** was found, which expires after a week. That
record is what stops the same fruitless search running on every play, and the
week is what lets lyrics added later be picked up.

Words with no timings expire differently: after a few days the entry is
flagged rather than dropped. The sources are asked again, because they gain
synced versions of songs they already had, and what is cached is kept to fall
back on. A re-check that finds nothing better, or cannot be made at all,
leaves the user exactly where they were — which is the only way a re-check is
worth doing automatically.

A source that *failed* is remembered separately from one that found nothing.
If nobody could look, the lookup reports a failure rather than "no lyrics
exist" — otherwise a momentary outage would be cached as a verdict and hide
the lyrics for a week.

### The lyrics service is answered-or-not, not reliable

LRCLIB returns 503 often enough to matter: a few requests in every dozen,
with no pattern to them. Treating the first one as final meant a song whose
lyrics are sitting there showed nothing at all, which is what the application
looks like when it is broken.

So a lookup tries once more before giving up. Once, not until it works: a
song lasts minutes and a user who sees nothing would rather be told than
waited at. The pause before the retry is there because an immediate one tends
to land on the same overloaded moment that refused the first.

A reply the service produced itself is not retried. 404 is an answer — it
means this track is not in the database — and asking the same question twice
gets the same answer more slowly. Being told to wait (429) is not an answer,
and is never remembered as a song without lyrics.

An exact match without times is not the end of a lookup either. The same song
is often there several times over, from different people, and only some of them
wrote the times down; the exact match may be one of the others. So the search
is asked as well, and the untimed words are what is shown if it has nothing
better.

The two requests a lookup makes each get the whole timeout. Sharing one
budget between them sounds tidier until the exact match is slow: the search
that follows is the step that finds the lyrics for a track whose metadata
does not line up exactly, and it would inherit whatever few hundred
milliseconds were left.

### Modules report, they do not decide

A module that finds no lyrics says so and stops. Whether that becomes a
desktop notification, a line on the wallpaper, a tooltip, or nothing at all is
the notification service's decision and nowhere else's.

Interrupting the user is held to the strictest rule in the project: only
"no lyrics found", only once per track, only when the track is **known** to be
music, only when notifications are on, never for a muted artist. An uncertain
verdict earns nothing, because being told that a cooking video has no lyrics
is worse than being told nothing.

The classification usually arrives after the lookup does, so an otherwise
eligible notification is held until the verdict is in rather than dropped for
want of one. Which of the two answers first should not decide what the user
sees.

### A word has a time, whether or not the file says so

A line drawn word by word needs to know when each word arrives, and almost no
lyrics file says. A few do: enhanced LRC writes a timestamp in angle brackets
before each word, and those are parsed into the line beside its text rather
than into it, so everything that only wants the line reads it exactly as
before.

For the rest the timing is worked out. A line has until the next line begins,
less a short gap so the last word is done before the next line arrives, and
that room is shared out over the words by how long they are, with a floor so
that a one-letter word is still seen to arrive. The room is bounded twice:
once outright, and once by the length of the text, because a verse followed by
an instrumental break has until the band stops playing and must not be
stretched across it.

It is arithmetic on positions in the track and nothing else — no clock, no
state, no memory of the last answer — so the same line always fills the same
way, and a view can ask for the whole line's timing on any frame it likes.

### How the words are shown is a style, and a style is a file

The theme decides what is around the words; the lyric style decides what the
words do. They are chosen apart from each other, so any look can be drawn in
any style, and both are properties of the same document.

A style is a QML file of its own and nothing else. The view holds a registry —
an id and the file it lives in — and loads the one the document names, handing
it one object to read everything from: the view model, the lyrics layer's
resolved properties, the colour of the current line, and the transition the
document asks for. A style that wants to know when each word is sung asks for
it; one that does not never hears of it. Adding a style is adding a file, a
line in the registry and an id in the schema, and no existing style is
touched.

In the editor a style is picked from cards rather than from a row of names,
because what a style does cannot be read off its name. A card is the same card
the themes use: the real view drawing the look being edited, here in each
style instead of in each theme.

A property may also say that it belongs to a choice — the caret to the
typewriter, the bounce to the words that pop in — and the editor leaves out a
row whose choice was not made, so a setting that would do nothing is never
offered. It is still a property like any other: it keeps its value, and a
document holding it is not changed by the condition being false.

Everything but the list needs word timing, and a file with no timestamps
cannot give it. Rather than drawing those styles against a guess, lyrics with
no timing fall back to the list, which is the one style that asks for none.

The timing itself is not sent frame by frame. The position arrives when it
jumps — a line change, a pause, a seek — and the view carries it forward on
its own clock, asking for it once per drawn frame. Nothing is sent down the
socket to say that a second has passed.

### The look is a document, and the schema is its only description

Every number the view draws with comes from a style document: a scene of
layers, each with typed properties, held as JSON. The view renders a document
and the editor edits one; neither owns the look.

What a document may contain is declared once, in `src/style`, as a table of
properties. Each says what type it is, what it may range over, what it
defaults to, what to call it and which group of the editor it belongs in.
Three things are derived from that one table rather than written three times:
the defaults a document falls back to, the validation a document is read
through, and the controls the editor builds. Adding a property is adding a
row; nothing has to be told about it, which is the whole reason the table
exists.

A document holds only what differs from those defaults. So a saved theme reads
as a list of decisions rather than of every number, setting a property back to
how it started leaves the document as it started, and a property added in a
later version arrives at its default rather than missing.

Anything the schema does not recognise is dropped and said out loud: an
unknown layer type, an unknown property, a value of the wrong type, a number
outside its range. A document can therefore be odd without being unusable,
which is what keeps a hand-edited file from leaving a blank desktop.

The document travels to the view as the data it already is, down the same
stream as the lyrics. The stream does not look inside it, so the look can gain
a layer or a property without the protocol changing.

### The words live in a box, not on the screen

The lyrics are drawn in a box with a size of its own: as tall as the number of
lines the document asks for, as wide as the fraction of the screen it asks
for, placed by an anchor and a nudge in the room left over. Everything that
leaves the box is clipped, and anything reaching its top or bottom edge fades
out over a few dozen pixels, so the clip is an edge rather than a cut.

It is the unsynced lyrics that made this necessary. A song with no timestamps
is a whole song at once, with no current line to follow and nothing to scroll
to. Drawn as one piece of text centred on the screen, any real song ran off
the top and the bottom and straight through the desktop's icons. The box binds
it instead: the first lines are shown, the rest is below the edge, and the
fade says there is more.

For the same reason the view is given lines rather than a block of text.
Unsynced lyrics are split into lines before they reach it, so there is one
kind of thing to draw and one box to fit it in.

### The screen is the only wall

The box used to be kept off the desktop's icon columns and out of whatever
the shell draws in front of the wallpaper. Both were measured, both were
subtracted, and the box was laid out in what was left.

None of that is here any more. The lyrics are drawn behind the icons, which
stay where they are and stay clickable, so words behind them are a choice
somebody is allowed to make; and a measurement that decides where the words
may go is a measurement that argues with the person dragging them. The box
goes where it is put, and the only edge it cannot cross is the edge of the
screen, where it would be no use to anybody.

The margin is what is left of that idea, and it is not a wall: it is where
the anchors lay an untouched box out from. Nudging or sizing the box takes
it straight past the margin.

What replaced the measurement is the preview showing the real icons, which
is a better answer to the same question: instead of the layout deciding
where the words will not be in the way, the person deciding can see what
they are placing them around.

### The music is heard on a thread of its own, and kept nowhere

A device hands over a few milliseconds of sound at a time, many times a
second, and each block has a transform run over it. That is real work, and
doing it where the window is drawn would show up as the window stuttering on
every beat, which is the one thing something that draws beats must not do.
So the capture has a thread, the analysis has another, and what crosses back
is a frame: three levels, a beat, a tempo, a phase and a list of band
levels.

One frame rather than seven signals, because all of it is measured from the
same block. Handing the parts over one at a time would let something read a
beat from one moment and a bass level from another.

Nothing of the audio survives the measurement. A block is measured and
dropped; there is no buffer of it anywhere, which is also why nothing here
can record anything.

The analysis is driven by the samples themselves rather than by a clock: a
beat at the ten thousandth sample happened when the music was ten thousand
samples old, whoever was playing it. That is what lets ten seconds of a
pulse train go through a test in a millisecond and land on exactly the
numbers ten real seconds would have.

Two things about real machines are worth stating. An endpoint may describe
itself in a format the engine will not hand back for listening — this
machine's speakers say eight channels and refuse — so a plain stereo format
at the same rate is tried next. And a tempo measured from onsets is folded
into the range people count in, because a pattern with something on every
half beat measures as twice the tempo and is the same music.

### A scene is elements, and a reaction belongs to the element it moves

The document was two layers with properties on them. It is now a list of
elements, of kinds the schema declares: a backdrop, the words, and whatever
circles, rings, rectangles, paths, pictures and strings somebody added. Two of them
are in every scene, one of those cannot be removed, and the rest are only
there because they were added. Everything else about them is what it always
was: typed properties, read on top of the schema's defaults, written out as
the handful that differ.

Where they make sense the drawn kinds share the same named properties, so a
reaction written for one shape means the same thing on another.

A reaction is kept with its element rather than in a list of its own.
Deleting an element then takes its reactions with it, and there is no second
place to go wrong. A reaction naming a property that does not exist is kept
and does nothing, the same way an unknown property in a theme file is: the
file may have been written by a newer version, and throwing it away would
quietly lose somebody's work.

What a reaction can be is deliberately little: a source, an amount, how
quickly it rises, how slowly it falls, and one of two curves. Two reactions
on one property add up, which is how anything more elaborate is written
without anything more elaborate existing.

### What the music is doing to a scene lives outside the document

A property with an attack and a release has a value that depends on what it
was a moment ago. That memory is not the document: the document is what the
user made, and the envelopes are what the music is doing to it. They live in
an engine of their own, keyed by element and reaction, and the document can
be swapped under it without anything that was already moving jumping back to
where it started.

Silence is told rather than inferred. A source that is not listening reads
as nothing however loud its last frame was, so everything lets go at its own
release and the scene settles instead of freezing.

### Nothing moves unless somebody can see it move

A scene that follows the music has a clock; a scene that does not has
nothing at all. Following the music is one question with one answer: the
document holds a reaction, or it holds something that listens on its own,
which is what a set of strings does. It is answered in the document itself
so that the thing which opens the audio device and the thing which draws the
scene can never disagree about it.

The clock runs only while that is true and the beat is actually arriving,
and stops again once every envelope has settled and every string is straight
once more. A theme with nothing bound to the music therefore
costs exactly what it cost before any of this existed.

The same question is asked once more, further out. The audio device is
opened only while a look that reacts is on screen, music is playing and the
desktop can be seen. Pausing closes it, silence closes it, hiding the lyrics
closes it and anything covering the desktop closes it; and with the device
closed every reaction lets go, the scene settles and the clock stops on its
own. One rule, enforced in the one place that knows all three answers.

Whoever draws the scene may move it on itself, once for every frame the
screen draws, and the view does: the motion is then as smooth as the display
and asleep whenever the display is. The model's own timer is the fallback
for a scene nobody is drawing that way, and gives way the moment somebody
is. Either way the scene is advanced by a measured length of time rather
than by a frame count, so it runs at the same speed on any monitor.

Only the scene is redrawn on those frames. The words and the backdrop are
told to lay themselves out again only when something they own is what the
music is moving, because laying text out sixty times a second to draw a
line that moved is the kind of work this application exists not to do.

### A set of strings is one wave, drawn several times

A set of strings is one element, not one per string: they are a set, they
move together, they are dragged together and how many there are is a setting
like any other. They also *move* as one. Strings each ringing on their own —
which is what plucking them gave — read as a tangle; the same wave drawn
several times reads as one object with a thickness.

The wave is two sine waves of nearly the same length added together, held by
a window that is nothing at both ends and widest in the middle. Adding them
is what gives a sound wave its look: long swells with a quiet place between
them, which drift along as the two travel in opposite directions. The window
is what keeps a string a string rather than a band across the screen.

What moves it is the level of whatever it listens to — the guitar range by
default, or the bass, the treble, or the beat — with a fast attack and a slow
release, so it swells and settles rather than flicking. At silence it is
straight. The frequencies each source covers are a table in one place, and
the bands arrive knowing what they cover, so a range means the frequencies it
says rather than whichever band happens to be nearest.

What differs between strings is only how far they swing and how faint they
are: all the same, smaller the further down, or arriving a moment later so
the movement travels down the set.

How far they swing is a share of the screen's height, and it is bounded by a
second setting rather than by the first one alone. A swing that only ever
scaled with the level would be a theme that works on quiet songs and crosses
the words on loud ones, which is a setting the user would have to tune per
song. The bound is checked where the swing is worked out, so nothing that
draws a string has to remember it.

What colour a string is drawn in is not decided here. The modes that answer
it — the album art's colours, the wallpaper's — are things only the view
knows, so the engine hands over how far each string swings and how faint it
is, and the view turns that into one colour per string. The engine does carry
how far round the wheel a slow turn has got, because that is something that
moves with the scene clock and the engine is what owns the clock.

None of that is drawing, so none of it is in the view: it is a plain class in
the style module with no clock, no Qt object and no idea what a pixel is. The
shape itself is a free function beside it, which the renderer calls, so the
curve a test measures and the curve on the screen are the same curve rather
than two copies of the same arithmetic.

### The scene is rows, not a list

Everything drawn arrives from the model as data, and while anything in the
scene moves that data is handed over sixty times a second. As a plain list
that is a new list every frame, and a view handed a new list throws away
everything it built and builds it again — every shape, every picture, every
record — for a frame in which one number changed.

So the scene is a model with a row per element. The same elements in the same
order is a change of values and nothing more, and the view keeps what it
built; anything else is a different scene and is built again. The list is
still there for C++ and for tests, where a snapshot is exactly what is wanted.

### A bar measures itself, because the spectrum is a slope

The analyser hands over the bands it was asked for, and they are not what a
row of bars wants. The top of a spectrum is always quieter than the bottom, by
a long way, so bars drawn straight from the bands are a slope that barely
moves at one end — and a quiet song is a line along the floor.

So each bar measures itself against its own recent loudest, which it forgets
slowly. The treble end then moves as much as the bass end, and a quiet
passage fills the screen as much as a loud one. The price is that a row of
bars says nothing about absolute loudness, which is not what anybody watches
it for.

Measuring against yourself has one thing it must never do, which is to take a
band holding nothing but hiss and scale it into a full bar of hiss. So a bar
is only believed when its own loudest is above a floor **and** above a
fiftieth of the loudest thing in the row; below that it is silence, and
silence is what it draws.

Rising quickly and falling slowly is the other half of it: the eye is given
time to see what it missed. The mark left at the top of each bar is the same
idea taken further, which is why it rests before it falls.

A row where one bar is frozen while the rest live reads as broken, and a
spectrum always has bands with nothing in them. Two things answer that. Each
bar is pulled towards the ones beside it — a quarter from each side, turned
down by a setting — applied to the levels after they have been worked out, so
it is diffusion against the attack pulling each bar back to its own band, and
it settles somewhere between rather than flattening the row. And while
something is playing, a slow wave runs along the whole row under everything
else, the size of the row's own loudness and a fraction of a bar tall. It is
a floor under the drawn height rather than a level of its own, and it goes
the moment nothing is playing, so a row at rest is still at rest and whoever
draws it can stop.

The row fills its width exactly. A bar's slot is the width shared out; the
gap is a share of that slot and the bar is what is left, which puts the first
bar against one margin and the last against the other with no part of a slot
left over at either end. That arithmetic is a free function beside the item
rather than something inside the painting, so the row a test measures is laid
out by the same arithmetic as the row on the screen.

All of them are one piece of geometry. Two hundred and fifty-six bars as two
hundred and fifty-six items would be two hundred and fifty-six things for the
scene graph to walk, batch and draw a hundred and twenty times a second, for
a row of rectangles; as one node it is one draw, and the measured frame times
are the same at two hundred and fifty-six bars as at ninety-six.

Where it stands is the room the desktop leaves free rather than the screen,
which is what puts it above the taskbar wherever that is — and the reflection
is drawn inside the row rather than below it, because below it is where the
taskbar starts.

### The words follow the record, because the two are one thing

A scene with a record in it is a record with the words under it, not a record
and some words. So the lyrics box can be linked to it: where there is a
record, the box sits under it and on its middle, and the anchor and the nudge
are left alone until somebody unlinks them.

It is the view that does it rather than the editor. Linking them in the editor
would mean writing new offsets every time the record was dragged, which would
be right on that screen and wrong on the next one; asking the document where
the record is and putting the words under it is right on both. The screen is
still the one edge neither can be pushed past.

### A picture cannot go down the stream, so its name does

The album art arrives as bytes, and the view may be in another process. A
stream is no place for megabytes of JPEG every time a media session is read,
so the art is written to a file both sides can open and the path travels
instead.

Two names, used in turn. A view loads pictures by name and keeps the one it
has when the name has not changed, so each new cover arrives under the other
name; and the same bytes twice — which is what a media session hands over
every time its metadata is read — are not written again at all.

It is painted onto the label rather than drawn over it. Cutting a square
picture to a round label in QML wants a shader, and this has to draw on
machines that have none; the record is already something painted, so the
cover is painted into it, which also means it turns with the label because it
is part of it. The only time it is painted again is while one cover is
becoming the next.

### A cover is made large here rather than looked for

A player's picture of the album is three hundred pixels across and a full
screen shows it at a thousand. There are shops with large ones, but each has
its rules about what its pictures may be shown for, a search by name finds
the song on another record with another cover, and a machine that is offline
gets nothing. The picture the player gives is always the right one. So that is
what the large one is made from, in `src/artwork`, by a network that has
learnt what pictures look like closer up.

A library that can run any network is a lot to carry for this one, which is
thirty-four layers of the same kind: every pixel a mix of the nine around it.
That one step is `convolution.h`, written twice, once for any processor and
once for those with AVX2. A cover takes about a second on four threads. The graphics card would do it in a tenth of that, but it is the one
drawing the desktop, and a card busy for that long is a wallpaper that stands
still.

The network guesses, and two things are done about it afterwards, both by going
back to the cover it was given. Its picture made small again should be that
cover, and what it is off by is added back: this keeps the colours, which the
cards and screens take from the picture, and thins the strokes of small writing.
And where a picture is calm the network takes the texture of a photograph for
noise and wipes it, so that skin comes out like plastic; there some of the
cover itself is laid over it, and as much grain as the cover has.

A browser hands over a hundred and fifty pixels, which makes six hundred.
Sending those through a second time was tried: the edges are sharper, but there
are more of them that were never on the cover, eyes above all, and measured
against the real large covers it is further off than once.

The small cover is shown at once and the large one takes its place. The last
dozen are kept in memory, since an album has one cover for all its songs. A
cover is not made while something has the whole screen, because that is a game or
a film, which wants the processor, and nobody would see it. Behind a maximised
window it is: a browser wants little, and the cover should be ready on the way back.

### A record is painted once and turned by the graphics card

A record is the same picture at every angle, so painting it again as it turns
would be the same work sixty times a second for something nobody could tell
apart. It is painted once — the vinyl, a few hundred grooves, the paper label
and the hole — into a texture, and after that only the angle changes.

What does not turn with it is drawn over it: the light lying across the disc,
and the needle. That is the whole trick of it. A highlight that turned with
the record would read as a picture being spun; one that stays still reads as a
record under a lamp.

The turning itself is a speed rather than an angle. The speed rises towards
full while a song is playing and falls back to nothing when it stops, each
over about a second, and the angle is what the speed has added up to. That is
also what says when to stop drawing: a record at a standstill needs no frames.

Which leads to a second question the scene has to ask. Something bound to the
music moves while the music is *heard*; a record turns while a song is
*playing*, whatever is coming out of the speakers. They are different
questions with different answers — a record turns on a machine with no audio
capture at all — so the document answers both, and the clock runs while either
is true.

### Depth without a blur, because there is no shader to blur with

A record slid out of its sleeve only reads as depth if there are shadows: one
under the composition, and one lying across the record where the sleeve is in
front of it. A shadow is a blur, and a blur is a pass over the screen with a
shader — which this has to do without, because the machines it runs on do not
all have one.

So a shadow is a handful of rounded shapes instead: each a little larger, a
little lower and a little fainter than the last, standing behind the thing
that cast it. Where they overlap they add up to something dark, and at the
edge only the faintest of them is left. From a step away that is a shadow,
and it is five rectangles rather than a pass over the screen.

The backdrop is the same problem answered the other way. The album art
blurred past recognition is not a blur worth computing honestly: shrinking
the picture to a dozen pixels across and letting the painter stretch it back
out averages it away and leaves its colours where they were, which is exactly
what is wanted. It costs one small scale when the track changes and nothing
at all per frame.

It is drawn by the view rather than by the scene, even though it is the
record that asks for it. A record may be in front of the words, and a
backdrop in front of the words is a backdrop over the words; so the record
says it wants one and the view puts it over the wallpaper, under everything
else.

### Forty thousand particles cost what four thousand cost

A ring of smoke is the first thing in this scene the processor could not
possibly move. Forty thousand positions written sixty times a second is
millions of writes a second for something nobody is looking at closely, and
it would make the quality setting a setting about whether the machine copes
rather than about how the ring looks.

So nothing is moved. Each particle has a place it belongs — a point round the
ring, with a little of its own randomness in where across the band it sits
and how big it is drawn — and that is written once, when the ring changes
size or count. Where it actually ends up is a function of where it belongs,
how far a slow wandering has travelled, and what the music is doing, worked
out in the vertex shader as it is drawn. Nothing is kept between frames, so
there is no second render target to ping-pong through and nothing to go
stale.

What the processor does per frame is hand over four numbers: how far the ring
is pushed out, how far the smoke has spread, how far the wandering has got,
and the colour. The engine that works those out knows nothing about
particles at all — it is a handful of followed values with a breath
underneath, and it is tested as such.

The three qualities are therefore a setting about density rather than about
cost, which is what the measured frame times say: the median is the same at
four thousand and at forty, and what grows is the tail by two milliseconds.

The light is added rather than laid over. The scene graph blends
premultiplied colour as source plus destination times one-less-the-source
alpha, so a fragment with an alpha of nothing leaves the destination whole
and adds its colour to it. That is what lets thousands of nearly invisible
specks build into smoke, and it needs no blend mode of our own.

### Ink is the one thing here that has to remember where it was

Everything else in this scene is a function of the moment: hand it the
music and the clock and it will tell you where every bar, string and
particle belongs. Ink is not. A filament is wherever the flow has carried
it since it was born, and there is no expression for that — the only way to
know is to have kept it.

Keeping it on the processor is out: sixty-five thousand positions rewritten
a hundred and twenty times a second is millions of writes a second, and it
would put the quality setting back to being about whether the machine
copes. So the state lives on the graphics card, in a pair of
floating-point textures that take turns: one is read while the other is
written, and they swap every frame. Four values a filament — where it is
and how fast it is going — and the processor never touches any of them.

What moves them is the curl of a noise field. Curl has the property that
matters here: a field made that way has nothing flowing into it and nothing
flowing out, so ink carried by it stays in strands instead of piling into
clumps and leaving holes. That technique, and the shape of the ping-pong
around it, is the one credited in `THIRD_PARTY_NOTICES`.

Three things follow from the state being on the card. Qt Quick's ordinary
scene graph cannot express any of it, so this one item drives the graphics
device directly through `QQuickRhiItem`, which is the public way in. Doing
that means including `rhi/qrhi.h`, which Qt holds compatible within a minor
series and no further — the price of a simulation that stays on the card,
and the only private Qt header this project uses. And the step is driven by
real elapsed time rather than by the scene's clock, because what it is
stepping is a thing with a memory; a frame that took half a second is
clamped, so a machine that stalled does not come back and throw the ink
across the paper.

### A stroke, not a dot

The first attempt at this drew each filament as a dot at where it is now,
and it looked like dust. The reason is arithmetic: a filament moving less
than its own width in a frame leaves a row of dots that do not touch, and
no amount of fading turns a row of separate dots into a line.

So a filament is drawn as the stroke it made — a quad spanning from where
it was to where it is, with both ends rounded off by the fragment shader.
Consecutive strokes share an end, and two round ends on the same spot are
one continuous line, so the trail is continuous at any speed including
none.

Where it was costs nothing to know: it is the other state texture, the one
the step has not overwritten yet. The only care needed is a filament born
this frame, whose previous place is wherever it died — a stroke from there
would be a line across the whole screen. The draw shader asks the same
question the step asked, from the same numbers, and collapses the stroke to
a point when the answer is yes.

### A strand is a line through where a filament has been

The first version of this kept the strands on a sheet that was never
cleared, only washed a little each frame, so a moving point left a line of
fading marks behind it. It is the obvious way to do it and it cannot be
made to work. A sheet washed a little every frame keeps a little of
everything forever, which is a haze, and what survives the wash is a smear
of where a filament was rather than a line through where it went. Every
setting that makes the strands longer also makes the haze thicker. There is
no balance point; there is only a different design.

So nothing survives a frame except a record. Every filament keeps the last
few dozen places it has been, in a column of its own in a float texture,
and what is drawn is the polyline through them: one thin quad per piece,
smoothed across its width, thinning and fading towards the tail. The paper
is cleared every frame. A strand is as long as its record, and the space
between strands is empty because nothing was ever put there.

The record is written whole every frame — one row of it new, the rest
copied — rather than a row at a time into a texture that survives between
frames. Writing one row means a one-row viewport and an agreement with the
drawing about which way up the rows go, and that agreement is exactly the
kind that breaks quietly. Written whole, through the same sampling the
drawing uses, there is nothing to agree about.

What a strand's colour is gets chosen at the very end, which is what lets
the same simulation be light strands added to the wallpaper or dark ones
laid over it without a single change to anything that moves.

Neither draws a panel. The wallpaper is the paper: where there is no ink the
pass writes nothing at all. Light strands are added by writing no opacity —
the scene blends premultiplied colour as source plus destination times
one-less-the-source-alpha, so an alpha of nothing leaves the wallpaper whole
and adds the strands to it. Dark ones carry their own opacity instead, and
darken only where they are.

### What the music is doing, as opposed to how loud it is this instant

Everything else measured from the sound answers one question: how much is
there right now. A level, a beat, a spectrum. None of it can tell a held
chord from a drum fill, or the quiet before a chorus from the chorus, and
those are the things that decide what an effect should be *doing* rather
than how hard it should be twitching. An effect driven by levels alone is an
effect that twitches in time and never changes its mind.

So there is a second layer of listening, in `audio/music_state_analyser`,
fed from the same blocks and riding out on the same frame: how loud this is
for this song, whether it is being held or struck, how far into a swell it
is, whether that was a drop, and whether anything is playing at all. It is
a plain class with no clock of its own — one analysis frame and how long
since the last one — which is what lets a test play a minute of invented
music through it in a millisecond.

Every threshold in it is a share of a range the song set itself. That is not
a refinement, it is the whole thing working at all: a fixed level for "loud"
is a setting that is wrong for most records, so what the analyser keeps is
the quietest and loudest this song has been lately and everything else is a
position between the two. The range follows the music quickly in one
direction and crawls back in the other — but *quickly* and not *at once*,
which is the part that took three attempts. Snapping the ceiling straight up
to any new peak sounds reasonable and makes the loudest moment of a song
exactly as loud as the moment before it, so a floor falling in reads as no
change at all.

The drop is the hard one, and it is two surges rather than one level. Not a
jump in loudness, because after a build-up the music is already at the top
of its own range and cannot rise; and not "is it percussive", because most
dance music is percussive from the first bar and that says nothing about
where the drop is. What a drop does is put this instant a long way above the
seconds behind it, in energy and in drumming at once — and the drumming part
has to be measured against how much drumming there already was rather than
against the song's range, or a four-second crescendo in a quiet passage
looks like the biggest thing that has ever happened.

Only Ink reads it so far. It is on the rhythm frame rather than beside it
for the same reason everything else is: it was worked out from the same
sound, and handing it over separately would let a listener read a drop from
one moment and a level from another.

### Turning the volume down is not the music getting quieter

What is captured is the sound coming out of the speakers, which means it is
whatever the player's volume slider left of it. Halve the slider and every
level, every beat and every drop halves with it, and the drawing goes quiet
for a reason that has nothing to do with the music. So the level is tracked
and taken out, in `audio/input_gain`, before the transform — it has to be
before, because a slider scales the waveform and the band levels are a
shaped sum of a transform of it, so scaling those back is a different
operation and comes to a different answer.

The difficulty is not undoing the slider. It is undoing the slider *without*
undoing the quiet verse before the loud chorus, which is the thing most
worth drawing. A gain that follows the sound closely does both.

So it follows slowly — over a minute, far slower than any phrase — and that
raises the real question: how is a volume change ever noticed at all, since
it looks exactly like a chorus arriving? A level that goes up and stays up.

It does not look like one. Turning a knob multiplies every sample by the
same number and changes nothing about what is playing; a chorus brings in
drums and cymbals. So the shape of the sound is measured as well, in a
number that scaling leaves exactly alone — the energy of the difference
between one sample and the next against the energy of the samples — and the
gain is allowed to hurry only when the level moved and the shape did not.

Which leaves one honest limitation: a passage that differs from the one
before it *only* in level, with no change of instrument at all, is
indistinguishable from the slider, and will be taken for it.

### A pause is somewhere to go, not somewhere to stop

Everything else in this scene can simply stop: a bar lies down, a string
goes straight, a ring freezes mid-breath and nobody minds. Ink cannot.
Filaments stopped in mid-air read as a crash rather than as a pause,
because they are visibly in the middle of going somewhere.

So silence is a place the ink goes rather than the moment it stops. For a
couple of seconds every filament is pulled towards the core, harder the
further out it is, until the whole thing has condensed into a cluster; the
cluster then breathes there for a moment; and only after both is the scene
allowed to stop drawing. Coming back is the same thing faster — six times
faster — because a song starting should look like the cluster bursting, not
like it slowly changing its mind.

That is why being at rest is a question this engine answers rather than
something the view works out: it is not at rest while it still has
somewhere to go.

### An effect no test can reach still has to be looked at

The ink draws nothing at all in the test suite. The suite runs on the
software renderer, which cannot keep a floating-point texture, so every
test of the ink exercises the fallback — correctly, and usefully, but it
means the simulation itself is never once drawn by anything that checks it.
The only other way to see it was to take over somebody's desktop.

So there is a third way, in `tools/ink_preview`: a render control, a real
QRhi, the same QML the application loads, drawing into a texture that no
window ever shows, with the step pinned so two runs come out the same and
ten seconds of ink take rather less than ten seconds to make. It writes the
frames out as pictures, reports what a frame cost, and will dump the
simulation's own state texture — where every filament is and how fast it is
going — as an image.

That last one is what matters. Four separate bugs in this effect produced
the same symptom, a dark block that would not go away, and each of the
first three had a plausible story that was wrong. Looking at the pictures
settled nothing. Reading the state texture settled it in one go: fifteen
thousand of thirty-six thousand filaments sitting on one spot with no
speed, which is not something any amount of staring at the output would
have said.

The lesson worth keeping is the ordinary one. A simulation that only exists
on the card needs a way to be read off the card, and it needs it before the
first bug, not after the fourth.

It was needed twice more, and the second time it was the record rather than
the state. The strands had come out as scribbles with corners in them, and
three rounds of tuning the speed, the lifetime and the size of the vortices
changed nothing about that. Written out as numbers, one filament's record
read: a place, a place four hundred pixels away, the first place again. Two
filaments interleaved, one row each, every frame. No picture would ever
have said that, and nothing about the picture suggested it.

### Two bugs that look like a tuning problem

Both of the hard ones this effect has had were a layout, and both of them
looked like a number that needed turning up.

The first was a uniform block. A new value was added to the shader's block
in the middle of it, and the arithmetic on the other side was not moved to
match, so the shader read one number as another: a flag as a slowly rising
clock, a clock as a beat. Everything still ran and everything still drew,
and what it drew was wrong in a way that looked like a field that needed
calming down. A uniform block is two declarations of one layout in two
languages, and nothing checks that they agree.

The second was which way up a texture is. A fragment's place down a render
target and a texel's place down a texture do not count the same way on
every graphics device, so a pass that reads a texture at the place it is
writing can be reading the mirror image of where it is writing. The state
was a square of texels, which meant it had rows, which meant it had that
question — and getting it wrong made the two textures it takes turns in
disagree about which texel holds which filament, so every other frame a
filament was somebody else.

The fix was not to answer the question. It was to lay the state out one
texel tall, so there are no rows and there is nothing to be upside down.
The record still has rows, because it is a record of moments, but it is
written whole and read through the same sampling, so its rows never have to
be matched to anything.

### A fallback can be a different picture, not a worse one

The ring needs a shader, and the rule everywhere else in this scene is that
whatever has a shader has a way of drawing without one. The tempting version
of that here is fewer particles drawn by a painter, and it is the wrong
version twice over: a few hundred specks painted one at a time costs a
painter more than forty thousand cost a graphics card, and what it draws is
specks rather than smoke.

So the fallback is a different picture of the same idea — a soft band of
colour round a circle, painted once and left alone. It does not breathe and
it does not answer the music, and that is the honest version: a still picture
of what the ring is, rather than a stuttering copy of what it does.

The ink answers the same way and for the same reason, with one more test to
pass first: it needs not only a shader but a graphics device that can draw
into a floating-point texture, because that is where the filaments live.
Where there is none, a still ink drawing is shown — a dark core with a few
long strands curling away from it.

Which of the two is on screen follows from the renderer, through the same
answer everything else uses. Exactly one is ever shown, which is what the
tests of it check, because two rings at once would be worse than either.

### A line a pixel and a half wide is made of triangles

A string is drawn as geometry handed to the graphics card rather than as a
stroked path. At the width a string wants — under two pixels on a usual
screen — a line is mostly edge, and the honest way to draw an edge is to let
the card fade between two vertices. Each string is a ribbon whose middle is
the colour and whose edges are the same colour at no opacity.

### Everything with a shader has a way of drawing without one

The scene has shaders of its own for the things a shader does better than
triangles: the edge and the light of a string, the shape and the light of a
bar, the sheen across a record, and a shadow. A rounded bar top out of
triangles is four steps that can be counted on the screen; out of a shader it
is a curve. A glow out of triangles is a second, wider copy of the thing with
an edge of its own; out of a shader it is a falloff. So where there is a
shader to run, the geometry carries where each corner is inside the shape
instead of a colour, and the shape itself is worked out per pixel.

Every one of them also has the plainer way, and the choice is made at run
time. Two things have to be true for the shader: the kit that built this had
the tool to bake shaders, and the renderer drawing the window is one that
runs them. The software renderer is not — it draws with a painter and has no
pipeline to put a shader in — and it is what a machine with no usable
graphics device falls back to, and what this project's tests draw with. A
renderer that has not said what it is gets the same answer, because a frame
of the plainer picture costs a frame of the plainer picture, where guessing
the other way costs a frame of nothing at all.

That makes the fallback the path the whole test suite exercises, which is the
right way round: it is the path that has to work on machines nobody here can
try. The shader path is checked on a real graphics device, and setting
`LW_NO_SHADERS` forces the plainer one on such a machine so the two can be
looked at and timed side by side.

Where the two must not differ is in what a theme means. Both paths draw the
same bars at the same widths and the same strings along the same curve; what
changes is how an edge and a light are made, never where anything is.

One thing about baking them is worth writing down, because it costs an
afternoon to find: a vertex shader used by a material of our own has to be
baked **batchable** as well as plain. The scene graph merges the nodes it can
merge and then asks for that form of the shader; without it the pipeline
cannot be built, and what is drawn is nothing at all.

### Animations are data too, and the beat has somewhere to come from

The transition between one line and the next is described by the document —
its kind, how long it takes, which curve it follows — and not by the QML. The
view reads the curve by the name the document holds rather than matching it
against a list of its own, so an easing added to the schema needs no change
in the view.

There is also an interface for a rhythm source, which reports no beat and
always will until something is written to produce one. It is here so that an
animation can be written against a beat rather than around one: a view bound
to it today reads zero and stands still, and it can tell "no beat right now"
from "nothing is listening", which are different things to animate.

### The editor builds itself out of the schema

Nothing in the editor knows the name of a single property. It asks the schema
which categories there are, asks it which properties belong to the open one,
and builds a control from each one's type and range. A property added to the
schema appears in the editor, in the right category, with the right control
and the right label, without a line of interface code being written for it.
There is a test that says so: every property of every layer has to be
reachable from some category.

The controls are a list model rather than a list, so that a value changing
updates the row in place. A list that was replaced whole would take the slider
the user is dragging with it.

### Two signals, because a drag is not a hundred edits

Every change is shown at once, on the preview and on the real desktop. That
is the point of the editor, and it is also the problem: dragging a slider
across its range produces a value per pixel, and each one would otherwise be
a step to undo and a write to the settings file.

So an edit asks for two different things. One says show this, which happens
for every value on the way past. The other says keep this, which happens when
a drag ends, and only if it ended somewhere other than where it started. The
history is a stack of whole documents; a document holds only what differs from
the defaults, so a couple of hundred of them cost almost nothing.

Undo and redo both commit. Undoing changes the look the application keeps and
not only the one it is showing, or closing the editor would bring back the
edit that was undone.

### The preview is the screen with a smaller lens on it

The preview is the real view component, drawing the real document over the
user's real wallpaper. It is laid out at the size of the real screen and then
scaled down as a whole, rather than laid out smaller.

That is what makes it worth anything. Every number in a document is in pixels
of the screen the lyrics will be on, so a margin of seventy-two pixels has to
look in the preview like seventy-two pixels will look on the desktop. A
preview that laid itself out in its own, smaller pixels would be a different
picture of a different style.

The words in it are an invented placeholder song on a loop. Somebody choosing
a colour should not have to wait for a chorus, the editor should look the same
every time it is opened, and lyrics are not decoration. The loop is the one
timer in the application that is not driven by music, and it runs only while
somebody is watching it: the window open, and a section with a preview in it.

### There is one window

Everything a person can change is in it, in two groups down the left: how the
lyrics look, and every other setting. Two windows would mean two places to
look for one thing, and "where do I turn the notifications off" would have an
answer that depends on which window happens to be open.

The two kinds of section do not look the same, because they are not the same
kind of question. A look section is a large live preview with its controls
beside it, since nothing about a look is a number anybody can picture without
seeing it. A settings section is a page of its own: there is nothing to
preview about which player to follow, and an undo history for a setting that
takes effect as it is made would be a button that undid nothing visible.

The settings pages are drawn with the same controls as the rest of the window
rather than taken from a control set. One window that is two styles inside is
two windows again, in the only way that matters to whoever is looking at it.

A setting is a value the user chose and `Settings` holds every one of them.
What the pages ask besides that is about the machine: which screens there are,
whether this desktop can start the application at login, where the log is.
Those have a class of their own, and the first run lives there too, because
the welcome asks two of the same questions and is gone for good once they are
answered.

### The preview shows the real desktop, not an idea of one

Somebody placing their words around their icons had nothing to place them
around: the preview drew a wallpaper and left the rest to the imagination.
It draws the real icons now, at the positions the shell has them, with their
own pictures and names, faded and with a switch to put them away.

They are read through the shell's own automation rather than by sending list
messages to the icon window. The folder view Explorer is drawing answers in
this process; a message would carry structures that would have to live in
Explorer's memory, which means writing into another process to ask where an
icon is. The supported route costs more code and no trust.

Nothing polls for them. The shell has no notification for an icon being
dragged, so they are read when the window opens, when the preview starts
again, and when the desktop reports a change big enough to move the columns.
An icon moved while the window is open is noticed the next time one of those
happens, which is the price of not asking over and over.

The pictures travel to the view as data rather than through an image
provider, so each one is owned by the row that holds it and lives exactly as
long as it does.

### A theme is a saved document, and a card is the view drawing it

Nothing about a theme is a new kind of thing: it is a style document with a
name, written out as the JSON it already turns into. That is what lets a
preset, a theme somebody saved and a theme that arrived in an email all be
the same object, and it is why picking one is an edit like any other rather
than a mode the editor has to be in.

A card is not a picture of a theme. It is the real view, drawing that theme's
document over the same placeholder song and the same wallpaper as the big
preview, scaled down. A picture would have to be made when the theme was
saved and would be wrong the moment the view learned to draw anything new;
this cannot be out of date with what picking the card does, because it is the
same component doing the same thing.

The view normally reads the look from the lyrics, over the stream, because
that is the one channel it has when it is running inside somebody else's
desktop shell. A card hands it a style of its own instead. Only the source
changes: everything the view does with a document is the same either way.

Files are one class, the cards are another, and neither knows about the undo
history. The library reads and writes; the model turns what it finds into
rows and reports what the user asked for; the composition root connects that
report to the editor. The editor has never heard of a file and the library
has never heard of a window.

### A property may ask for a better control than its type

The editor builds a control out of each property's type, and for most of them
that is the right answer: a number is a slider, a colour is a swatch. For a
handful it is not. Nine anchors are nine places on a screen, not nine words in
a row; a font is one of the hundreds installed on this machine, not something
to be typed correctly from memory.

So a property may name a control in the schema. Empty, which is the usual
case, means whatever the type calls for, and that is what keeps adding a
property free. Naming one is the single thing that reaches the editor's own
code, and a test says the schema only ever names controls the editor can
actually build.

### The colour from the album art is a colour, not a picture

What is wanted from a cover is not what colour it is, which is usually a muddy
brown, but what colour lyrics can be written in over a wallpaper. Those are
different questions. The picture is sorted into coarse buckets of hue, the
busiest bucket that is colourful enough wins, and anything too dark to read is
lifted until it is not. A cover with no colour in it has no answer and says so
rather than offering grey.

The art arrives as bytes, because nothing in `core` may depend on the GUI and
a media source has it as a file anyway. It is not cleared when the track
changes: it comes from the same read of the metadata that the track does and
usually arrives first, since the track is debounced and it is not. A source
says there is no art by sending none, which both of them do for every track.

The colour travels to the view as text, for the same reason the style document
travels as data: the stream carries what the view needs and knows nothing
about drawing. Nothing to borrow is said with a fully transparent colour
rather than an invalid one, because an invalid QColor still reports full alpha
and would be drawn as black.

### Offsets arrive through a provider

The engine asks one object for an offset and has no idea where the number
comes from. Today it is the manual setting; a per-track correction, or an
estimator that listens to the system audio output, becomes another provider
next to it and the engine does not change.

## Threading

There is one rule: the thread that owns an object is the only one that touches
its state.

Three places have to cross threads, and they do it differently because the
problems differ.

**Windows media callbacks** arrive on operating system thread pool threads. A
small bridge holds the target under a mutex; callbacks take the mutex, check
the target is still there, and queue their work. The bridge is closed *before*
subscriptions are torn down, so a callback already running makes teardown wait
for it and one starting afterwards finds nothing to call.

**The lyrics cache** is SQLite, which is disk, which must never run on the
thread drawing the screen. It lives on a thread of its own and is reached by
queued calls.

**Making a cover large** is a second of arithmetic, on a pool of one thread at
the lowest priority with a few helpers beside it. It is handed the bytes of the
cover and hands back bytes; the only thing shared is a flag that says the
cover is not wanted any more, looked at between two layers.

QtDBus delivers on the thread owning the connection, so the Linux media source
has nothing to marshal at all — and says so, because the absence of
marshaling there is otherwise suspicious next to the Windows backend.

## What the platforms do differently

| | Windows | KDE Plasma |
| --- | --- | --- |
| What is playing | Global System Media Transport Controls | MPRIS over D-Bus |
| Which player | the system decides | our own rules, since several can be playing |
| Position | reported with the timeline, no polling | polled once a second while playing; MPRIS has no notification for it |
| The view | a window moved inside Explorer's own | a plugin the Plasma shell loads |
| Reaching the view | directly, same process | a local socket |
| Covered desktop | reported by foreground hooks | **not implemented**; see the known gaps |

The MPRIS player-selection rules are the one piece of Linux-specific policy
that is compiled and tested on every platform, because it is rules rather than
D-Bus, and rules are what get them wrong.

## Known gaps

- **Fullscreen detection on KDE.** A normal application on Wayland is not told
  what other windows are doing, by design. The state stream carries the flag
  and the view honours it; only the detection is missing, and it needs a route
  through the compositor.
- **The KDE plugin has never been run.** CI builds Windows only, so nothing
  checks that it still compiles either.
- **Listening to the music is Windows only so far.** The Linux side opens
  the monitor of the default sink through the sound server's own client
  library, and is left out of the build when that library is not installed.
  None of it has been compiled or run on a Linux desktop.
- **Nothing consumes the beat yet.** The analysis, the interface and the
  invented beat for the preview are all here; what binds a property to them
  is the sub-step after this one.
- **Multiple monitors** are selectable but only lightly exercised.
- **The LRC `[offset:]` tag** is read and reported but not applied. Players
  disagree about whether a positive value shifts lyrics earlier or later, and
  guessing would silently misplace every line of any file that uses it.
- **Nothing keeps the words off the taskbar.** The box goes where it is put
  and stops at the edge of the screen, so a box dragged to the bottom of a
  screen with a taskbar on it has its last line behind the taskbar. The
  status line is kept a margin clear of the bottom edge, which covers the
  usual case; the rest is the user's to see and to move.
- **The desktop's icons are read on Windows only.** On KDE the view is a
  plugin inside the shell, and the preview there would have nothing to ask.
- **A theme cannot be deleted from the editor.** Saving under a name that is
  already yours replaces it, which is the only way to tidy up from inside;
  the files are in a directory of their own and are a file manager's business
  until there is a reason to disagree.
- **The album art is read on Windows only so far.** The MPRIS side reads the
  file a player points at and ignores a picture that is somewhere on the web,
  which would mean a network request that class has no business making. None
  of it has been run on a Linux desktop.
- **An outline has no thickness.** Qt draws text outlines one pixel wide and
  offers no say in it, so there is no property for something the view could
  not honour.
