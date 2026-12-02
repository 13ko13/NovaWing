# Usage: powershell -File encode.ps1 -Frames <folder of f0000.png...> [-NoEncode]
# If <folder>\glow has the same frames, they are blurred and screened onto the frames first (bloom) into <folder>\comp.
# Makes Data/Movie/BossAppear2.mp4 and .ogv (Theora + silent vorbis; DxLib logs an error without an audio track).
param([Parameter(Mandatory = $true)][string]$Frames, [switch]$NoEncode)
$ErrorActionPreference = "Stop"
$ff = (Get-Command ffmpeg -ErrorAction SilentlyContinue).Source
if (-not $ff) {
    $ff = Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages" -Recurse -Filter ffmpeg.exe | Select-Object -First 1 -ExpandProperty FullName
}
$root = (Resolve-Path (Join-Path $PSScriptRoot "..\..\..")).Path
$dst = Join-Path $root "Data\Movie"
$source = $Frames
$glow = Join-Path $Frames "glow"
if (Test-Path $glow) {
    $source = Join-Path $Frames "comp"
    New-Item -ItemType Directory -Force $source | Out-Null
    $filter = "[1:v]format=gbrp,split=3[a][b][c];" +
              "[a]gblur=sigma=4[a1];[b]gblur=sigma=14[b1];[c]gblur=sigma=46[c1];" +
              "[a1][b1]blend=all_mode=screen[ab];[ab][c1]blend=all_mode=screen[bloom];" +
              "[0:v]format=gbrp[base];[base][bloom]blend=all_mode=screen:all_opacity=0.7,format=rgb24"
    Get-ChildItem $Frames -Filter "f*.png" | ForEach-Object {
        & $ff -y -loglevel error -i $_.FullName -i (Join-Path $glow $_.Name) -filter_complex $filter -frames:v 1 -update 1 (Join-Path $source $_.Name)
    }
}
if ($NoEncode) { return }
$in = Join-Path $source "f%04d.png"
& $ff -y -framerate 30 -i $in -f lavfi -i "anullsrc=r=44100:cl=stereo" -shortest -c:v libx264 -pix_fmt yuv420p -crf 16 -preset slow (Join-Path $dst "BossAppear2.mp4")
# -g 1 (every frame is a keyframe): with ffmpeg 9.0.1, inter frames from libtheora came out broken (green blocks and ghosts).
& $ff -y -framerate 30 -i $in -f lavfi -i "anullsrc=r=44100:cl=stereo" -shortest -c:v libtheora -q:v 7 -g 1 -pix_fmt yuv420p -c:a libvorbis -q:a 0 (Join-Path $dst "BossAppear2.ogv")
