# Draws the pictures the settings window's galleries ship with: one for each
# theme, lyric style and card, made by the offscreen preview tool on the real
# graphics card and kept in src/app/previews, which is built into the
# application. Run it again after changing how a theme, style or card looks.
#
#   powershell -ExecutionPolicy Bypass -File tools\make_gallery_pictures.ps1
#
# With -Only cards, looks, screens or themes it draws those alone, so that
# several can be drawn at the same time.
#
# Needs a release build (cmake --build --preset release) and Qt on the PATH.

param([string[]]$Only = @("themes", "cards", "looks", "screens"))

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$tool = Join-Path $root "build\release\bin\ink-preview.exe"
$out = Join-Path $root "src\app\previews"
$work = Join-Path ([System.IO.Path]::GetTempPath()) "lw-gallery-frames-$PID"

if (-not (Test-Path $tool)) {
    throw "ink-preview is not built: run cmake --build --preset release first"
}

function Draw([string]$theme, [string]$file, [string[]]$extra, [int]$seconds = 3, [int]$at = 0) {
    # The picture is the last frame kept: kept late, so that a theme that
    # builds up over time (a trail, a history) has built up.
    # Or, asked for, one frame in particular.
    $last = if ($at -gt 0) { $at } else { $seconds * 60 - 1 }
    $arguments = @("--theme", $theme, "--seconds", "$seconds", "--every", "$last",
                   "--width", "1920", "--height", "1080", "--out", $work,
                   "--still", (Join-Path $out $file)) + $extra
    & $tool @arguments | Out-Null
    if ($LASTEXITCODE -ne 0) {
        throw "ink-preview failed for $file"
    }
    Write-Host "  $file"
}

# Themes: the scene alone, without the words or the song's name, as the gallery
# shows them.
if ("themes" -in $Only) {
Write-Host "themes"
# These move with the beat and stand almost still between two, so they are
# caught on one: the pretended drum lands a moment before the 184th frame, a few
# frames sooner or later each time. Draw one again if it came out between two.
$onTheBeat = "cover_lens", "silk", "block_heart", "sound_sea", "orb"
# And these where they are at their fullest.
$fullest = @{ "filaments" = 168; "spectrum_device" = 156; "pixel_heart" = 156; "fish" = 150 }
# The fish swims all over the screen: this has it in the middle just then.
$there = @{ "fish" = @("--set", "fish.x=0.325", "--set", "fish.y=0.64") }
Get-ChildItem (Join-Path $root "themes") -Filter *.json | ForEach-Object {
    $at = if ($_.BaseName -in $onTheBeat) { 184 } else { [int]$fullest[$_.BaseName] }
    Draw $_.BaseName ("themes\" + $_.BaseName + ".jpg") (@("--no-words", "--set", "lyrics.showTrackLine=false") + $there[$_.BaseName]) $(if ($at -gt 180) { 4 } else { 3 }) $at
}
}
# Lyric styles have no pictures here: they show the user's own look in each
# style, so the window draws them itself, once, and keeps what it drew.

# Cards: each card in the middle of the screen, large enough to be seen, with the
# window's own sample cover.
if ("cards" -in $Only) {
Write-Host "cards"
foreach ($card in "vinyl", "glass", "polaroid", "minimal", "ticket", "cinema", "cyber",
                  "booklet", "aura", "gradient", "led", "terminal", "pocket", "strip",
                  "brutal", "newspaper", "fold", "tape", "player", "capsule", "festival",
                  "swiss", "float", "marquee", "letterpress", "jukebox", "zine", "psych",
                  "palette", "seven", "sheet") {
    # The widest two would fill the picture at the others' size.
    $size = if ($card -in "vinyl", "glass") { "0.58" } else { "0.85" }
    # The folded newspaper is shut between two lines, and open again a second on.
    # The record is caught once round, with its label the right way up.
    $long = if ($card -eq "fold") { 6 } elseif ($card -eq "vinyl") { 8 } else { 5 }
    $at = if ($card -eq "vinyl") { 470 } else { 0 }
    # These two come blended with the desktop, on a pane made of it.
    $blend = if ($card -in "float", "seven") { "true" } else { "false" }
    Draw "default" ("cardStyle\" + $card + ".jpg") @("--set", "lyrics.cardStyle=$card",
                                                    "--set", "lyrics.cardSize=$size",
                                                    "--set", "lyrics.cardBlend=$blend",
                                                    "--set", "lyrics.anchor=center",
                                                    "--artwork", (Join-Path $out "sample-cover.jpg")) $long $at
}
}

# The looks a card can be drawn in, and where the festival poster puts the cover: the
# part of the card that tells them apart, with the window's own sample cover.
if ("looks" -in $Only) {
Write-Host "looks"
foreach ($look in @("capsule", "cardCapsuleLook", "classic", "0.9", "0,220,1920,640"),
                  @("capsule", "cardCapsuleLook", "glass", "0.95", "0,220,1920,640"),
                  @("cinema", "cardCinemaLook", "classic", "0.95", "410,455,1100,367"),
                  @("cinema", "cardCinemaLook", "wide", "0.95", "42,313,1836,612"),
                  @("cyber", "cardCyberLook", "hud", "0.95", "320,180,1280,427"),
                  @("cyber", "cardCyberLook", "shard", "0.95", "410,181,1099,366"),
                  @("cyber", "cardCyberLook", "sign", "0.95", "410,181,1099,366"),
                  @("tape", "cardTapeLook", "deck", "0.95", "456,184,1008,336"),
                  @("tape", "cardTapeLook", "clear", "0.95", "400,171,1120,373"),
                  @("tape", "cardTapeLook", "pocket", "0.95", "400,171,1120,373"),
                  @("festival", "cardFestivalCover", "hills", "0.95", "592,694,736,245"),
                  @("festival", "cardFestivalCover", "sun", "0.95", "592,694,736,245"),
                  @("festival", "cardFestivalCover", "photo", "0.95", "592,694,736,245"),
                  @("festival", "cardFestivalCover", "band", "0.95", "592,694,736,245"),
                  @("festival", "cardFestivalCover", "backdrop", "0.95", "592,694,736,245")) {
    $card, $key, $value, $size, $box = $look
    # The case's label has room for the first line, not for two at once.
    $seconds = if ($value -eq "clear") { 3 } else { 6 }
    $folder = if ($card -eq "festival") { "festival-covers" } else { "$card-looks" }
    Draw "default" ("$folder\" + $value + ".jpg") @("--set", "lyrics.cardStyle=$card",
                                                    "--set", "lyrics.$key=$value",
                                                    "--set", "lyrics.cardSize=$size",
                                                    "--set", "lyrics.anchor=center",
                                                    "--artwork", (Join-Path $out "sample-cover.jpg"),
                                                    "--still-box", $box) $seconds
}

# And what the fish is cut from.
New-Item -ItemType Directory -Force (Join-Path $out "fish-looks") | Out-Null
foreach ($look in "leaves", "paper", "threads") {
    Draw "fish" ("fish-looks\" + $look + ".jpg") @("--no-words", "--set", "lyrics.showTrackLine=false",
                                                   "--set", "fish.x=0.325", "--set", "fish.y=0.64",
                                                   "--set", "fish.look=$look",
                                                   "--still-box", "315,326,1290,430") 3 150
}
}

# The full-screen screens: a line of the song settled on each, with the time and
# the window's own sample cover on the ones that show them. Not the last frame, for by
# then some of them are letting go of the line.
if ("screens" -in $Only) {
Write-Host "screens"
New-Item -ItemType Directory -Force (Join-Path $out "screens") | Out-Null
foreach ($screen in "belt", "gatefold", "shadow", "cue", "bars", "arcs", "side", "halves",
                    "flap", "desk", "cover", "ink", "night", "horizon", "stripes", "eclipse",
                    "pool", "reed", "sky", "pull", "label", "blocks", "copy", "spray", "chant",
                    "kaleidoscope", "fish", "smoke") {
    Draw "default" ("screens\" + $screen + ".jpg") @("--screen", $screen, "--clock", "18:42",
                                                     "--artwork", (Join-Path $out "sample-cover.jpg")) 3 150
}

# The looks of the ones that have more than one.
Write-Host "screen looks"
$looksOf = @{ "belt" = "cover", "record", "dots", "colours"
              "gatefold" = "cover", "record", "dots", "colours"
              "kaleidoscope" = "petals", "glass", "cover", "marbling"
              "fish" = "leaves", "paper", "threads" }
foreach ($screen in $looksOf.Keys) {
    New-Item -ItemType Directory -Force (Join-Path $out "screen-looks\$screen") | Out-Null
    foreach ($look in $looksOf[$screen]) {
        Draw "default" ("screen-looks\$screen\" + $look + ".jpg") @("--screen", $screen, "--screen-set", "look=$look",
                                                                   "--artwork", (Join-Path $out "sample-cover.jpg")) 3 150
    }
}

# The statue is turned by every line that comes, so a few of them go by first: she has
# swayed to one side, is seen from her side, and from the front.
New-Item -ItemType Directory -Force (Join-Path $out "screen-looks\statue") | Out-Null
$words = Join-Path ([System.IO.Path]::GetTempPath()) "lw-gallery-words-$PID.txt"
foreach ($pose in @("screens\statue.jpg", "sway", 3), @("screen-looks\statue\sway.jpg", "sway", 3),
                  @("screen-looks\statue\turn.jpg", "turn", 6), @("screen-looks\statue\still.jpg", "still", 1)) {
    $lines = @("A line before it") * ($pose[2] - 1) + "First line of the placeholder song"
    # In quotes, for a full stop in them whatever language Windows is in.
    $times = ($pose[2] - 1)..0 | ForEach-Object { "$(4 - 0.5 * $_)" }
    [System.IO.File]::WriteAllLines($words, [string[]]$lines)
    Draw "default" $pose[0] @("--screen", "statue", "--screen-set", ("look=" + $pose[1]),
                              "--words", $words, "--times", ($times -join ",")) 8 470
}
Remove-Item $words -ErrorAction SilentlyContinue
}

Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
Write-Host "done: $out"
