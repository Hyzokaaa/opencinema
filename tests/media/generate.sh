#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Reference media for tst_media_suite: one-second clips covering the codecs,
# containers, audio and subtitle formats people actually play. Generated in
# CI with the system ffmpeg; nothing is committed.
#   tests/media/generate.sh <output-dir>
set -euo pipefail
out="${1:?output directory}"
mkdir -p "$out"
cd "$out"

ff() { ffmpeg -v error -y "$@"; }
V="testsrc2=size=320x180:rate=24:duration=1"
A="sine=frequency=440:sample_rate=48000:duration=1"

cat > subs.srt <<'SRT'
1
00:00:00,100 --> 00:00:00,900
Hola, mundo
SRT
cat > subs.ass <<'ASS'
[Script Info]
ScriptType: v4.00+
[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Default,Arial,20,&H00FFFFFF,&H000000FF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,1,0,2,10,10,10,1
[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
Dialogue: 0,0:00:00.10,0:00:00.90,Default,,0,0,0,,{\b1}Hola{\b0}, mundo
ASS

clip() { # name video-args audio-args extra...
    local name=$1 vargs=$2 aargs=$3; shift 3
    # shellcheck disable=SC2086
    ff -f lavfi -i "$V" -f lavfi -i "$A" $vargs $aargs "$@" "$name"
}

# Video codecs × containers
clip h264-aac.mp4        "-c:v libx264 -pix_fmt yuv420p"        "-c:a aac"
clip h264-high10.mkv     "-c:v libx264 -pix_fmt yuv420p10le"    "-c:a aac"
clip hevc-aac.mp4        "-c:v libx265 -pix_fmt yuv420p -tag:v hvc1" "-c:a aac" -x265-params log-level=error
clip hevc-main10.mkv     "-c:v libx265 -pix_fmt yuv420p10le"    "-c:a opus -strict -2" -x265-params log-level=error
clip hevc-main12.mkv     "-c:v libx265 -pix_fmt yuv420p12le"    "-c:a aac" -x265-params log-level=error
clip vp9-opus.webm       "-c:v libvpx-vp9 -b:v 200k -deadline realtime" "-c:a libopus"
clip vp8-vorbis.webm     "-c:v libvpx -b:v 200k -deadline realtime" "-c:a libvorbis"
clip av1-opus.mkv        "-c:v libaom-av1 -cpu-used 8 -b:v 200k" "-c:a libopus"
clip mpeg2-mp2.mpg       "-c:v mpeg2video"                      "-c:a mp2"
clip mpeg2-ac3.ts        "-c:v mpeg2video"                      "-c:a ac3"
clip mpeg4-mp3.avi       "-c:v mpeg4"                           "-c:a libmp3lame"
clip theora-vorbis.ogv   "-c:v libtheora"                       "-c:a libvorbis"
clip h264-pcm.mov        "-c:v libx264 -pix_fmt yuv420p"        "-c:a pcm_s16le"
clip mjpeg-pcm.avi       "-c:v mjpeg"                           "-c:a pcm_s16le"
clip h264-flac.mkv       "-c:v libx264 -pix_fmt yuv420p"        "-c:a flac"
clip h264-eac3.mkv       "-c:v libx264 -pix_fmt yuv420p"        "-c:a eac3"
clip h264-ac3-51.mkv     "-c:v libx264 -pix_fmt yuv420p"        "-c:a ac3 -ac 6"
clip h264-aac-71.mp4     "-c:v libx264 -pix_fmt yuv420p"        "-c:a aac -ac 8"
clip h264-flv.flv        "-c:v libx264 -pix_fmt yuv420p"        "-c:a aac"
clip h264-3gp.3gp        "-c:v libx264 -pix_fmt yuv420p -profile:v baseline" "-c:a aac -ar 16000 -ac 1"

# Odd shapes and timing
ff -f lavfi -i "testsrc2=size=180x320:rate=30:duration=1" -c:v libx264 -pix_fmt yuv420p portrait.mp4
ff -f lavfi -i "$V" -c:v libx264 -pix_fmt yuv420p -metadata:s:v rotate=90 rotated.mp4
ff -f lavfi -i "testsrc2=size=320x180:rate=60:duration=1" -c:v libx264 -pix_fmt yuv420p hfr-60.mp4
ff -f lavfi -i "$V" -vf "setpts='if(lt(N,12),PTS,PTS*2)'" -fps_mode vfr -c:v libx264 -pix_fmt yuv420p vfr.mkv
ff -f lavfi -i "$A" -c:a libmp3lame audio-only.mp3
ff -f lavfi -i "$A" -c:a flac audio-only.flac
ff -f lavfi -i "$V" -c:v libx264 -pix_fmt yuv420p video-only.mkv

# Subtitles inside the container
ff -f lavfi -i "$V" -f lavfi -i "$A" -i subs.srt -map 0 -map 1 -map 2 -c:v libx264 -pix_fmt yuv420p -c:a aac -c:s srt subs-srt.mkv
ff -f lavfi -i "$V" -f lavfi -i "$A" -i subs.ass -map 0 -map 1 -map 2 -c:v libx264 -pix_fmt yuv420p -c:a aac -c:s ass subs-ass.mkv
ff -f lavfi -i "$V" -f lavfi -i "$A" -i subs.srt -map 0 -map 1 -map 2 -c:v libx264 -pix_fmt yuv420p -c:a aac -c:s mov_text subs-movtext.mp4
# Two audio tracks with languages
ff -f lavfi -i "$V" -f lavfi -i "$A" -f lavfi -i "sine=frequency=880:sample_rate=48000:duration=1" \
   -map 0 -map 1 -map 2 -c:v libx264 -pix_fmt yuv420p -c:a aac \
   -metadata:s:a:0 language=jpn -metadata:s:a:1 language=spa dual-audio.mkv

rm -f subs.srt subs.ass
ls -1 | wc -l
