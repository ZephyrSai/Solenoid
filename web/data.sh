#!/bin/zsh
# Works out what the browser version is given ready made, into .build/data. Run it after build.sh whenever a table, its ink or a song has changed.
set -eu; cd "${0:A:h}/.."; O=.build/app; D=.build/data; mkdir -p $D; objs=(); for f in src/*.cpp src/*.mm; do [[ $f = src/render.mm || $f = src/app.mm ]] || objs+=("$O/${f:t}.o"); done
clang++ -std=c++20 -O2 -fobjc-arc -fno-rtti -mmacosx-version-min=26.0 -DNDEBUG -Wall -Wno-deprecated-anon-enum-enum-conversion web/data.mm $objs -flto -framework AppKit -framework ImageIO -framework Metal -framework QuartzCore -framework CoreText -framework AudioToolbox -framework Accelerate -framework CoreAudio -framework AVFAudio -framework GameController -framework CoreHaptics -o .build/webdata; .build/webdata $D
for t in leviathan totality watch; do cwebp -quiet -q ${QUALITY:-84} -m 6 -sharp_yuv $D/$t.png -o $D/$t.webp & done; wait; ls -l $D | awk '{print $5, $9}'
