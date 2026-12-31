#!/bin/sh
set -e
python3 tools/apptest/phone.py /tmp/ph
ffmpeg -loglevel error -y -f lavfi -i testsrc=size=640x360:rate=25:duration=20 -f lavfi -i sine=frequency=440:duration=20 -c:v libx264 -pix_fmt yuv420p -c:a aac /tmp/ph/DCIM/Camera/20261231_120000.mp4
ffmpeg -loglevel error -y -f lavfi -i sine=frequency=330:duration=30 -metadata title="Test tone" -metadata artist="DottiOS" /tmp/ph/Music/song.mp3
rm -rf /tmp/ph/Android /tmp/ph/.hidden
