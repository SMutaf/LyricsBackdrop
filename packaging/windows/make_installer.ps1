# Makes LyricsBackdrop-Setup.exe, the one file people download, out of a
# release build: the application, the parts of Qt it uses, Microsoft's C++
# runtime, the themes and the licences, gathered in one folder and packed.
#
#   powershell -ExecutionPolicy Bypass -File packaging\windows\make_installer.ps1
#
# Needs a release build (cmake --build --preset release), Qt's windeployqt on
# the PATH or given with -QtBin, Visual Studio 2022, and Inno Setup 7.
#
# What it makes is in build\installer: the folder as it will be installed,
# which can be run as it is, and the setup program beside it.

param(
    [string]$QtBin = "C:\Qt\6.8.3\msvc2022_64\bin",
    [string]$InnoSetup = ""
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$built = Join-Path $root "build\release\bin\lyricsbackdrop.exe"
$out = Join-Path $root "build\installer"
$folder = Join-Path $out "LyricsBackdrop"

function Find-First([string]$what, [string[]]$places) {
    foreach ($place in $places) {
        $found = Get-Item $place -ErrorAction SilentlyContinue | Sort-Object FullName | Select-Object -Last 1
        if ($found) {
            return $found.FullName
        }
    }
    throw "$what was not found"
}

if (-not (Test-Path $built)) {
    throw "the application is not built: run cmake --build --preset release first"
}

$deploy = Get-Command windeployqt.exe -ErrorAction SilentlyContinue
$deploy = if ($deploy) { $deploy.Source } else { Find-First "windeployqt" @(Join-Path $QtBin "windeployqt.exe") }
$packers = @("$env:LOCALAPPDATA\Programs\Inno Setup 7", "$env:ProgramFiles\Inno Setup 7")
if ($InnoSetup) {
    $packers = @($InnoSetup)
}
$packer = Find-First "Inno Setup 7" ($packers | ForEach-Object { Join-Path $_ "ISCC.exe" })
$runtime = Find-First "the Visual C++ runtime" @(
    "$env:ProgramFiles\Microsoft Visual Studio\2022\*\VC\Redist\MSVC\14.*\x64\Microsoft.VC143.CRT")

if (Test-Path $folder) {
    Remove-Item -Recurse -Force $folder
}
New-Item -ItemType Directory -Force $folder | Out-Null

Copy-Item $built $folder
Copy-Item -Recurse (Join-Path $root "themes") $folder

# Qt. Its QML is named by the sources, because the application's own is inside
# the program, where the tool cannot see it. Left out: the software OpenGL,
# which nothing here draws with, and what is only for developers.
& $deploy --release --no-translations --no-compiler-runtime --no-opengl-sw `
    --skip-plugin-types qmltooling,generic `
    --qmldir (Join-Path $root "src") (Join-Path $folder "lyricsbackdrop.exe") | Out-Null
if ($LASTEXITCODE -ne 0) {
    throw "windeployqt failed"
}

# The looks Qt has for its controls, of which the colour picker uses one and
# that one falls back on two others.
foreach ($style in "Imagine", "Material", "Universal", "Windows") {
    Remove-Item -Recurse -Force (Join-Path $folder "qml\QtQuick\Controls\$style")
    Get-ChildItem $folder -Filter "Qt6QuickControls2$style*.dll" | Remove-Item -Force
}

# The lyrics cache is SQLite. The other databases want programs nobody has.
Get-ChildItem (Join-Path $folder "sqldrivers") -Exclude "qsqlite.dll" | Remove-Item -Force

# Microsoft's runtime. windeployqt leaves it to an installer of Microsoft's
# own, which would ask for an administrator.
foreach ($name in "msvcp140", "msvcp140_1", "msvcp140_2", "msvcp140_atomic_wait",
                  "vcruntime140", "vcruntime140_1") {
    Copy-Item (Join-Path $runtime "$name.dll") $folder
}

# Without these it starts and quietly does nothing it is for.
foreach ($needed in "platforms\qwindows.dll", "sqldrivers\qsqlite.dll",
                    "tls\qschannelbackend.dll", "imageformats\qjpeg.dll",
                    "qml\QtQuick\Controls\FluentWinUI3\qmldir", "themes\default.json") {
    if (-not (Test-Path (Join-Path $folder $needed))) {
        throw "$needed did not arrive"
    }
}

$licences = Join-Path $folder "licenses"
Copy-Item -Recurse (Join-Path $PSScriptRoot "licenses") $licences
# The text of the licence itself is among those of the folder just copied.
Copy-Item (Join-Path $root "COPYRIGHT.md") (Join-Path $licences "LyricsBackdrop.md")
Copy-Item (Join-Path $root "THIRD_PARTY_NOTICES.md") $licences

& $packer /Qp "/DFolder=$folder" "/O$out" (Join-Path $PSScriptRoot "lyricsbackdrop.iss")
if ($LASTEXITCODE -ne 0) {
    throw "Inno Setup failed"
}

$setup = Get-Item (Join-Path $out "LyricsBackdrop-Setup.exe")
$size = (Get-ChildItem -Recurse -File $folder | Measure-Object Length -Sum).Sum
"{0} {1}: {2:N1} MB, {3:N0} MB installed" -f $setup.Name, $setup.VersionInfo.ProductVersion.Trim(),
    ($setup.Length / 1MB), ($size / 1MB)
"SHA-256 " + (Get-FileHash $setup.FullName -Algorithm SHA256).Hash.ToLower()
