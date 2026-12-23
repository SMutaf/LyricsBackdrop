# Draws the pictures the settings window's galleries ship with: one for each
# theme, lyric style and card, made by the offscreen preview tool on the real
# graphics card and kept in src/app/previews, which is built into the
# application. Run it again after changing how a theme, style or card looks.
#
#   powershell -ExecutionPolicy Bypass -File tools\make_gallery_pictures.ps1
#
# Needs a release build (cmake --build --preset release) and Qt on the PATH.

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$tool = Join-Path $root "build\release\bin\ink-preview.exe"
$out = Join-Path $root "src\app\previews"
$work = Join-Path ([System.IO.Path]::GetTempPath()) "lw-gallery-frames"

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

# Themes: the scene alone, without the words, as the gallery shows them.
Write-Host "themes"
# These move with the beat and stand almost still between two, so they are
# caught on one: the pretended drum lands a moment before the 204th frame.
$onTheBeat = "cover_lens", "silk", "spiral_galaxy", "block_heart", "sound_sea", "orb"
Get-ChildItem (Join-Path $root "themes") -Filter *.json | ForEach-Object {
    $at = if ($_.BaseName -in $onTheBeat) { 204 } else { 0 }
    Draw $_.BaseName ("themes\" + $_.BaseName + ".jpg") @("--no-words") $(if ($at -gt 0) { 4 } else { 3 }) $at
}
# Having no theme is a card too: the plain look, without the words.
Draw "default" "themes\none.jpg" @("--no-words")

# Lyric styles have no pictures here: they show the user's own look in each
# style, so the window draws them itself, once, and keeps what it drew.

# Cards: each card in the middle of the screen, large enough to be seen.
Write-Host "cards"
foreach ($card in "none", "vinyl", "glass", "polaroid", "letter", "minimal", "cd", "ticket",
                  "cinema", "cyber", "note", "cassette", "receipt", "booklet", "aura", "gradient", "led",
                  "terminal", "pocket", "holo", "strip", "brutal", "hifi", "newspaper", "fold",
                  "tape", "player", "deck", "setlist", "capsule",
                  "festival", "pass", "swiss", "float", "marquee", "letterpress", "jukebox", "zine", "psych", "palette", "seven", "vu", "sheet") {
    # Glass is seen through, so it is drawn over a theme with something to see.
    $under = if ($card -in "glass", "capsule") { "galaxy" } else { "default" }
    # The folded newspaper is shut between two lines, and open again a second on.
    $long = if ($card -eq "fold") { 6 } else { 5 }
    Draw $under ("cardStyle\" + $card + ".jpg") @("--set", "lyrics.cardStyle=$card",
                                                    "--set", "lyrics.cardSize=0.85",
                                                    "--set", "lyrics.anchor=center") $long
}

# The full-screen screens: a line of the song settled on each, with the time and
# the window's own sample cover on the ones that show them.
Write-Host "screens"
New-Item -ItemType Directory -Force (Join-Path $out "screens") | Out-Null
foreach ($screen in "belt", "gatefold", "shadow", "cue", "bars", "arcs", "side", "halves",
                    "flap", "desk", "cover", "ink", "night", "horizon", "stripes", "eclipse",
                    "pool", "reed", "sky", "pull", "label", "blocks", "copy", "spray", "chant") {
    Draw "default" ("screens\" + $screen + ".jpg") @("--screen", $screen, "--clock", "18:42",
                                                     "--artwork", (Join-Path $out "sample-cover.jpg"))
}

Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
Write-Host "done: $out"
