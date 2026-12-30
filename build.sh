#!/bin/zsh
# Builds Solenoid.app next to this script. Needs Xcode, nothing else.
set -eu; cd "${0:A:h}"; O=.build/app; mkdir -p "$O"; objs=(); pids=()
F=(-std=c++20 -O2 -flto -fobjc-arc -fno-rtti -fvisibility=hidden -mmacosx-version-min=26.0 -DNDEBUG -Wall -Wno-deprecated-anon-enum-enum-conversion)
for f in src/*.cpp src/*.mm; do X=(); [[ $f = *synth.cpp || $f = *tracks.cpp || $f = *listen.cpp ]] && X=(-O3 -ffast-math -fno-finite-math-only); objs+=("$O/${f:t}.o"); clang++ $F $X -c "$f" -o "$O/${f:t}.o" & pids+=$!; done
(xcrun metal -std=metal3.2 -mmacosx-version-min=26.0 -O2 -c src/shaders.metal -o "$O/shaders.air" && xcrun metallib "$O/shaders.air" -o "$O/default.metallib") & pids+=$!
[[ -f res/Solenoid.icns ]] || { clang++ -std=c++20 -fobjc-arc tools/icon.mm -framework AppKit -o "$O/icon" && "$O/icon" "$O/Solenoid.iconset" && iconutil -c icns "$O/Solenoid.iconset" -o res/Solenoid.icns; }
for p in $pids; do wait $p; done
A="$O/Solenoid.app"; rm -rf "${A:?}"; mkdir -p "$A/Contents/MacOS" "$A/Contents/Resources"
clang++ $F $objs -Wl,-dead_strip -framework AppKit -framework Metal -framework QuartzCore -framework CoreText -framework AudioToolbox -framework Accelerate -framework CoreAudio -weak_framework GameController -weak_framework CoreHaptics -o "$A/Contents/MacOS/Solenoid"
strip -x "$A/Contents/MacOS/Solenoid"; cp res/Info.plist "$A/Contents/"; cp "$O/default.metallib" res/Solenoid.icns res/NOTICES.txt "$A/Contents/Resources/"; cp -R res/music "$A/Contents/Resources/music"
codesign -s - --force --options runtime "$A" 2>/dev/null; rm -rf ./Solenoid.app; mv "$A" ./Solenoid.app; du -sh Solenoid.app
