# How ff2fps works

Addresses are offsets from the start of `FatalFrameII.exe`, Steam build 23673670. The mod does not use them: it finds each place by a byte pattern (`src/sites.h`) that must match exactly once.

## Judder fix

The game's update loop and its renderer run separately and are joined by a one-slot mailbox. A limiter holds updates to 120 a second, each with a fixed 1/120 s step. When rendering is slower, updates that are never drawn are overwritten in the mailbox, so the number of steps between two drawn frames varies.

| Place | Offset | What the mod does |
|-|-|-|
| Limiter wait loop | `0x15fe600` | Keeps waiting until the renderer has picked up the previous update |
| Mailbox pick-up | `0x146af90` | Signals that the renderer took an update |
| Game clock | `0x1203a0` | Sets the update rate from the real time since the last update |
| Frame rate menu table | read at `0xb56d3e` | Keeps code that reads the rate from the menu in agreement with the clock |
| Controller rumble | `0xc1089b` | Counts down in real time at any rate, not only at 30, 60 and 120 |
| Animation history buffers | `0x156d840`, `0x1573510` | Sizes them for the full rate, because they outlive any momentary rate |

- **The wait is bounded.** The gate stops waiting 100 ms after the previous update (loading, minimised window) and then lets the game run freely for one second. While it waits, the thread still runs the game's queued jobs.
- **Pacing** (`src/pace.c`). The step follows a short average of recent frame times, so one uneven frame does not jerk the camera. The difference from real time is carried forward, limited to 0.1 s, which keeps the game speed exact. The lowest rate is 20 fps, and a frame longer than 0.1 s is dropped the way the game drops it.
- **30 and 60 are never written** unless they are the selected rate. The game sets those values itself in places, and the mod has to be able to tell the difference.

## Resolution slider fix

The menu stores two values: the slider as a fraction (`0x2c31888`) and, for DLSS, a quality option made from it (`0x2c31910`).

| Slider | Option | DLSS mode asked for a size | DLSS mode it runs in |
|-|-|-|-|
| 75 and up | 0 | Ultra Quality (77%) | Quality |
| 65 to 74 | 1 | Quality | Quality |
| 60 to 64 | 2 | Balanced | Balanced |
| 50 to 59 | 3 | Performance | Performance |
| below 50 | 4 | Ultra Performance | Ultra Performance |

The function that picks the render size with DLSS (`0x90f460`) only looks at the option. The function used with the other upscalers (`0x90f130`) takes the same arguments and uses the slider: output height × slider, rounded up in steps of 36 rows.

- From 50% up, the mod calls the second function in place of the first.
- At 100%, it also changes the DLSS mode from Quality to DLAA (`0xf2b68b`).
- Below 50%, nothing changes.

The two fixes are independent. If one cannot be applied, the other still works.

## Starting up

Steam's wrapper decrypts the game's code after the mod has loaded, and only then makes it executable again. The mod waits up to two minutes for both before it looks for its patterns.

## Tests

- `build\test.exe` checks the pacing maths: game speed, no build-up of error when the rate changes, hitches and bad input.
- `build\test.exe <path to exe>` also checks that every pattern matches once, at the offsets above. The copy of the game on disk is encrypted by Steam's wrapper, so this needs an unwrapped copy. Do not share game files.
- `mingw32-make build/hold.asi` makes a test version that slows rendering in stages, with the fix off and then on in each. It uses fixed offsets, so it only works with the build named above. Use it with `Log=1`. The judder table in the README comes from it.
- To check the slider, turn on OptiScaler's log (`LogToFile=true`, `LogLevel=1`) and look for `Evaluate Input Resolution`. Delete the old log before each run and test several slider values, not just 100%.
