# Solenoid

Pinball for the browser and the Mac: three original tables, real physics, and music the tables move to.

**[Play it in your browser](https://zephyrsai.github.io/Solenoid/)** on a phone, tablet or computer, or
**[download the Mac app](https://github.com/ZephyrSai/Solenoid/releases/latest)** (16 MB, macOS 26 or later on Apple silicon).

![Leviathan](images/leviathan.jpg)

The game has moving light, bright colours and pulses that follow the music. The first screen offers a calm light, and every effect has its own switch in Settings.
If flashing light can make you ill, choose Calm light, and stop if you feel unwell.

| Table | What it is | What it is built on |
|---|---|---|
| **Leviathan** | A sea beast in the middle of the table. Break its teeth, then shoot the open maw. Three locks start Frenzy. | The crowd-pleaser: one big target everybody understands at once |
| **Totality** | An eclipse. Fast ramps and orbits that chain, an upper flipper round the corona, a magnet that pulls the balls together. | The flow table: shots that feed the next shot |
| **Grand Complication** | A watch. Every mode moves the hands of a working dial; twelve hours open Midnight. A small raised table of its own up on the left. | The deep table: a long road to one great ending |

| Totality | Grand Complication |
|---|---|
| ![Totality](images/totality.jpg) | ![Grand Complication](images/grand-complication.jpg) |

Each table has six modes, a multiball, a wizard mode, a skill shot, chains, a bonus, an extra ball and five goals that stay reached. The table guide in the menu explains all of it.

## Playing

| | Keyboard | Controller | Touch |
|---|---|---|---|
| Flippers | ← → or Z and / or the two Shift keys | LT RT, LB RB, or left on the pad and B | the left and right halves of the screen |
| Launch | hold Space, let go | hold A, let go, or pull the right stick back | hold the round button, or drag it down like a plunger |
| Nudge | A, W, D | flick the left stick | a quick swipe while a finger is down |
| Camera | C (four of them) | X | the small button under Pause |
| Pause | Esc (Q in a browser's full screen) | Menu | the Pause button |
| Full screen | F | | the button at the top right |

The browser version sees whether it is on a phone, a tablet or a computer and brings the right controls; plug in a controller or touch the screen and it changes over. Phones can be held either way, and start on the relaxed difficulty.

* **Kinds of game:** Classic, One ball, Five minutes, Practice. One to four players, taking turns.
* **Save for later:** pause and choose it, or just quit. Carry on puts every ball back where it was, as fast as it was.
* **Settings:** three difficulties, three or five balls, A and B swapped, and a switch for every effect. All effects are on to begin with; the first screen offers a calm light instead.
* Records with names for each table and each kind of game are kept on the Mac in `~/Library/Application Support/Solenoid`, and in a browser in that browser. Nothing is ever sent anywhere.

## Building

The Mac app needs macOS 26 and Xcode.

```bash
./build.sh
```

The browser version is the same C++ game turned into WebAssembly, with the picture in WebGL 2 and the words on the page. It needs the Mac app's build first, `cwebp`, Node and the `rust-lld` that comes with Rust.

```bash
web/data.sh && node web/build.mjs
```

It writes the finished site into `docs`. `node web/build.mjs --test` makes a copy with a pretend sound device into `.build/page`, for checks. `compare` and `web/compare-sound.mjs` play the same piece with both sound engines and hold one against the other.

`./build-tools.sh check flash soak games sound screens pace` builds the test tools into `.build`. They play the game without a window and without ever opening the speakers:

| Tool | What it does |
|---|---|
| `check` | controller, kinds of game, records, saving and damaged saves, settings, random input, whole games, and what reaches the speaker (into memory) |
| `soak` | a bot plays a table for hours, with or without shoves, and reports any ball that gets stuck or leaves the table |
| `games` | whole games with the rules on: scores, length, how often each thing happens |
| `flash` | how often each part of the picture swings between light and dark in a second |
| `sound` | loudness of every sound and every part of every song |
| `screens` | a picture of any screen |
| `pace` | how long whole frames take at any size, and how much memory is used |

## How it is made

| File | |
|---|---|
| `src/sim` | the machine: 4000 steps a second, always the same ones, so a game can be saved in the middle of a shot |
| `src/build`, `leviathan`, `totality`, `watch` | the tables. Every wall is said once, and is both what the ball touches and what is drawn |
| `src/rules` | lamps, modes, multiballs, scores |
| `src/mesh`, `art`, `render`, `shaders.metal` | shape, print and light. The light of the bulbs is worked out on the graphics card when a table is brought out |
| `src/stage` | camera, moving parts, and the world around the table |
| `src/tracks`, `synth`, `audio` | songs, what is heard in them, and every sound of the machine, tuned to the song |
| `src/game`, `words`, `board`, `pad`, `app` | menus, dot display, controller, window |
| `web/src` | the browser's side: picture, sound output, touch, page |
| `web/shim` | the small part of the C and C++ libraries the browser version needs |
| `web/shaders.mjs` | turns `shaders.metal` into the browser's shading language |

## Credits

Music by **Scott Buckley** (CC BY 4.0, www.scottbuckley.com.au): *Nightfall*, *Electric Dreams*, *Resonance*, *Convergence*. Recorded instruments from the Versilian Community Sample Library (CC0). Details of what was changed are in [res/NOTICES.txt](res/NOTICES.txt).

The tables, rules and art are original and copy no real machine. Solenoid is not connected with the makers of any pinball machine or of any other pinball game.
