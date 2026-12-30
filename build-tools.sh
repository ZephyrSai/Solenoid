#!/bin/zsh
# Builds the test tools into .build. None of them ever opens the speakers.
set -e; cd "${0:A:h}"; O=.build/test; mkdir -p "$O"; objs=(); pids=()
F=(-DSOL_TEST -std=c++20 -O2 -Wall -Wno-deprecated-anon-enum-enum-conversion -fobjc-arc -mmacosx-version-min=26.0)
for f in src/*.cpp src/*.mm; do [[ $f = src/app.mm ]] && continue; o="$O/${f:t}.o"; objs+=("$o"); X=(); [[ $f = *synth.cpp || $f = *tracks.cpp || $f = *listen.cpp ]] && X=(-O3 -ffast-math -fno-finite-math-only); [[ $o -nt $f && -z $(find src -name '*.h*' -newer "$o") ]] || { clang++ $F $X -c "$f" -o "$o" & pids+=$!; }; done
[[ .build/default.metallib -nt src/shaders.metal && .build/default.metallib -nt src/shared.h ]] || { (xcrun metal -std=metal3.2 -mmacosx-version-min=26.0 -O2 -c src/shaders.metal -o .build/shaders.air && xcrun metallib .build/shaders.air -o .build/default.metallib) & pids+=$!; }
for p in $pids; do wait $p; done; pids=()
L=(-framework AppKit -framework ImageIO -framework Metal -framework QuartzCore -framework CoreText -framework AudioToolbox -framework AVFAudio -framework Accelerate -framework CoreAudio -framework GameController -framework CoreHaptics)
for t in "$@"; do f=(tools/$t.*(N) web/$t.mm(N)); clang++ $F $f $objs $L -o ".build/$t" & pids+=$!; done; for p in $pids; do wait $p; done; echo built
