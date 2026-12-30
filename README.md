# ff2fps

**Smooth camera movement below 120 fps, and a resolution slider that works with DLSS, for Fatal Frame II: Crimson Butterfly REMAKE.**

The mod fixes two separate things:

1. **Judder.** The game updates itself 120 times a second however fast your PC renders. Below 120 fps, some frames get one update and others get two (or more), so the camera moves unevenly even at a steady 90 fps. The mod runs exactly one update per rendered frame, sized to the time that really passed.
2. **The resolution slider with DLSS.** With DLSS selected, the game turns your percentage into one of five fixed sizes and never goes above 77%, even at 100%. The mod makes the slider mean what it says, and 100% gives real DLAA (native resolution).

> **Early version.** The measurements below were taken at the title screen. Full gameplay, movies, loading and controller rumble have not been tested thoroughly yet. Please open an issue if something looks or feels wrong.

---

## Before and after

**Judder**, with rendering slowed down on purpose and the game set to 120 fps:

| Rendering at | Frames with exactly one update, without the mod | With the mod |
|-|-|-|
| about 87 fps | 62% | **100%** |
| about 44 fps | 0% | **100%** |

The frame rate stayed the same and the game kept its normal speed.

**Resolution slider**, with DLSS on a 2560x1440 screen:

| Slider | Without the mod | With the mod |
|-|-|-|
| 100% | 1969x1107 | **2560x1440** (DLAA) |
| 90% | same as 100% * | **2368x1332** |
| 80% | same as 100% * | **2112x1188** |
| 70% | the DLSS Quality size * | **1856x1044** |

\* Read from the game's code. The other sizes were measured.

The game rounds sizes up in steps, so you can get up to 2.5% more than you picked at 1440p. Below 50% the mod leaves the game's own behaviour alone.

---

## Installing

There is no ready-made download yet, so you need to [build it](#building-from-source) first.

1. You need something that loads `.asi` files. The mod has only been tested with [OptiScaler](https://github.com/optiscaler/OptiScaler), with `LoadAsiPlugins=true` in `OptiScaler.ini`.
2. Open the game folder. In Steam, right-click the game, then **Manage → Browse local files**.
3. Copy `build/ff2fps.asi` and `src/ff2fps.ini` into the `plugins` folder there.
4. Start the game.

To check that it works, open `plugins/ff2fps.log`. It should say:

```
DLSS resolution slider fix: on
ff2fps 1.0 active, fix on (F10 switches it)
```

**To uninstall,** delete `ff2fps.asi`, `ff2fps.ini` and `ff2fps.log`. The mod never changes any game files.

---

## Controls and settings

**F10** turns the judder fix on or off while you play, so you can compare. A sound confirms it. The slider fix is always on.

| Setting in `ff2fps.ini` | Default | What it does |
|-|-|-|
| `Enabled` | 1 | Judder fix on when the game starts |
| `Log` | 0 | Set to 1 to write frame statistics to `ff2fps.log` every second |

---

## Things to know

- **Set the game's frame rate limit to 120.** The judder fix works below whatever limit you choose. It does nothing at the 30 fps setting.
- **Below 20 fps** the game slows down.
- **Real NVIDIA DLSS has not been tested.** The slider was tested on an AMD card, where OptiScaler replaces DLSS with FSR. The game asks for the same sizes either way, but nobody has checked yet that NVIDIA's DLSS accepts all of them.
- **Changing the slider while the game is running** has not been tested. If the picture looks wrong, restart the game.
- **Frame generation** has not been tested.
- **Game updates** can move the code the mod needs. It looks for that code by pattern. If something is missing, that fix stays off, the game runs as normal and the log says so. The mod was made for Steam build 23673670.

---

## Reporting a bug

Say what happened, whether F10 changes it, your frame rate and limit, your graphics card and your slider value. Set `Log=1`, reproduce the problem and attach `ff2fps.log`.

---

## Building from source

You need Windows and MinGW-w64 (`gcc` and `mingw32-make`).

```
mingw32-make
build\test.exe
```

This makes `build/ff2fps.asi` and runs the timing tests. How it works, and how to check it against a new game version, is in [docs/TECHNICAL.md](docs/TECHNICAL.md).

---

## Credits and licence

- ff2fps is released under the MIT licence. See [LICENSE](LICENSE).
- It uses [MinHook](https://github.com/TsudaKageyu/minhook) (BSD 2-Clause, in `third_party/minhook`).
- Its sister project for Nioh 3, which has the same kind of engine, is [nioh3fps](https://github.com/yogesh1239/nioh3fps).
- This is an unofficial fan project. It is not affiliated with or endorsed by Koei Tecmo or Team NINJA. Use it at your own risk.
