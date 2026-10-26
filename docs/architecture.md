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

An unofficial source is treated as something that may vanish: it is one among
several, it can be switched off, and nothing depends on it being there.

### Nothing found is not the same as nobody looked

This distinction runs through the whole lyrics path, and it is the one that
decides whether the application quietly stops working.

The cache records what it is told. If a lookup reports "no lyrics exist", that
record stands for a week. So the only thing allowed to say it is a lookup
where **every** source managed to look and none of them had anything. One
source down, or one still out at the deadline, and the answer is a failure
instead — nothing is recorded and the next play tries again.

### The cache wraps the chain rather than joining it

Lyrics sources are asked in order and the first that finds something wins.
The cache is not one of them. It wraps the whole chain, because only a wrapper
can do both halves of the job: answer a lookup before it is made, and record
what came back.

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
If nobody could look, the chain reports a failure rather than "no lyrics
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
gets the same answer more slowly.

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

### Themes are data

Every number the view draws with comes from a JSON file. Adding a theme is
adding a file. A theme may set one colour and say nothing else; anything it
does not mention keeps its value, and anything nonsensical is refused rather
than applied, so a theme can look wrong without making the view unusable.

The settings window's Appearance section does not replace the theme: it writes
a small set of overrides that are merged over it. A setting the user never
touched is absent from the overrides, so the theme's own value survives.

### Offsets arrive through a provider

The engine asks one object for an offset and has no idea where the number
comes from. Today it is the manual setting; a per-track correction, or an
estimator that listens to the system audio output, becomes another provider
next to it and the engine does not change.

## Threading

There is one rule: the thread that owns an object is the only one that touches
its state.

Two places have to cross threads, and they do it differently because the
problems differ.

**Windows media callbacks** arrive on operating system thread pool threads. A
small bridge holds the target under a mutex; callbacks take the mutex, check
the target is still there, and queue their work. The bridge is closed *before*
subscriptions are torn down, so a callback already running makes teardown wait
for it and one starting afterwards finds nothing to call.

**The lyrics cache** is SQLite, which is disk, which must never run on the
thread drawing the screen. It lives on a thread of its own and is reached by
queued calls.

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
- **The KDE plugin has never been run.** It compiles in CI; nothing more.
- **Multiple monitors** are selectable but only lightly exercised.
- **The LRC `[offset:]` tag** is read and reported but not applied. Players
  disagree about whether a positive value shifts lyrics earlier or later, and
  guessing would silently misplace every line of any file that uses it.
