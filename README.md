# CHIMERA — a generative LED engine for ESP32-C3

A native **ESP-IDF** firmware that drives a 1-D WS2812B strip with an ever-changing
generative LED art engine: a bank of **23 pattern generators** — 11 organic *field*
patterns (reaction-diffusion, cellular automata, noise, waves…) and 12 geometric
*object* patterns (colliding/mixing blocks, moiré combs, tilings…) — a shared colour
palette that continuously crossfades between fresh generated palettes, and a scene
orchestrator that holds each pattern for a few minutes then slowly morphs into the next.
A Gledopto ESP-NOW remote adds live curation — mark patterns you like, skip ones you
don't, and the engine remembers them.

This is private project for festival deco I just share here for people who want to use the code.
I don't offer any help if this contantly crashes your ESP or makes your LED strip go up in smoke. You have been warned.
I also develop/compile this in a powershell under Windows on my laptop, because I want to make changes on the run (or during festivals) and can't run FreeBSD on it for reasons. Hence the *.ps1 build/flash/monitor scripts.
And if you want to build this on Linux, also don't ask me. I don't know Linux; I'm a UNIX user. I know FBSD, Solaris, SunOS, IRIX and other obsolete stuff.


> Rewritten from an Arduino sketch to native ESP-IDF after it got out of hand and too complicated and I wanted auto-build scripts. bla bla bla.

---

## Hardware

| Part | Detail |
|------|--------|
| MCU board | **Seeed XIAO ESP32-C3** (RISC-V, 160 MHz, single-core, no FPU) |
| LEDs | **200 × WS2812B** (addressable, GRB order) — count set by `LED_COUNT` |
| Remote | **Gledopto GL-RC-002WL** (ESP-NOW / "WizMote" protocol) — wireless, no wiring |
| Link to PC | USB-C (native USB-Serial-JTAG) for flashing + serial monitor |

### Pin connections

The LED data line is on **GPIO2** (silkscreen **D0** on the XIAO C3). Set via
`LED_DATA_PIN` in `main/config.h`.

```
  ESP32-C3 (XIAO)              WS2812B strip
  ┌──────────────┐            ┌───────────────┐
  │  D0 / GPIO2  ├───────────►│ DIN           │
  │  GND         ├──────┬─────┤ GND           │
  │  5V (VBUS)*  │      │     │ +5V           │
  └──────────────┘      │     └───────────────┘
                        │
              external 5 V supply (−) ── common ground
              external 5 V supply (+) ── strip +5V
```

Wiring notes:
- **Power the strip from an external 5 V supply**, not the board's USB — 200 WS2812B
  LEDs can draw several amps at full white. Tie the supply ground to the board ground.
- Recommended: a **330–470 Ω** resistor in series on the data line, and a
  **1000 µF** capacitor across the strip's 5 V/GND near the first LED.
- The XIAO C3's `5V`/`VBUS` pin only carries USB power — do not run 200 LEDs through it.

> XIAO silkscreen labels are **not** raw GPIO numbers. `D0=GPIO2, D1=3, D2=4, D3=5,
> D4=6, D5=7, D6=21, D7=20, D8=8, D9=9, D10=10`. `config.h` uses the **GPIO** number.
> (The macro is named `LED_DATA_PIN`, never bare `DATA_PIN`, to avoid a FastLED-era
> template-name collision — moot under ESP-IDF but kept for clarity.)

---

## Build, flash, monitor

Requires **ESP-IDF v5.5.4** installed (this repo targets `esp32c3`). Helper scripts
(PowerShell) wrap the toolchain:

```powershell
# Compile only (never touches the serial port — safe for CI/automation)
powershell -ExecutionPolicy Bypass -File .\build-only.ps1

# Flash the built firmware (default port COM8 — pass -Port to change)
powershell -ExecutionPolicy Bypass -File .\flash.ps1 -Port COM8

# Serial monitor (Ctrl+] to exit). Add -Capture to log to a file.
powershell -ExecutionPolicy Bypass -File .\monitor.ps1 -Port COM8
```

First build only: fetches the `espressif/led_strip` managed component (needs internet).
Console runs over the C3's **USB-Serial-JTAG** at 115200 baud.

Prefer `esptool` directly? Two batch flashers are provided (edit the `-p COM…` port):

```
flash.bat        # writes the merged image CHIMERA-merged.bin at 0x0 (first flash / recovery)
flash-app.bat    # writes just the app (build/CHIMERA.bin) at 0x10000 (fast reflash)
```

Rebuild the merged image after a fresh build with:

```
esptool.exe --chip esp32c3 merge-bin -o CHIMERA-merged.bin --flash-mode dio --flash-freq 80m \
  --flash-size 4MB 0x0 build/bootloader/bootloader.bin 0x8000 build/partition_table/partition-table.bin \
  0x10000 build/CHIMERA.bin
```

---

## Architecture

Decoupled layers with **two kinds of generator**:

- **Field generators** (the organic family) emit a **scalar field** — one 0–255 intensity
  per LED, no colour — which the shared **Colorizer** maps to RGB through its palette LUT.
- **Object generators** (the geometric family) emit **RGB directly**, so objects carry real
  colours that mix in RGB space (a red block over a blue one blends to magenta). They still
  *sample* their base colours from the shared palette, so they track its colour crossfades.

The **Orchestrator** owns colorization and produces the final RGB frame, so both kinds
compose uniformly — and any scene can cross-fade into any other, scalar or RGB.

```
                       ┌───────────────────────────────────────────┐
   GENERATE task       │  Orchestrator  → final Rgb framebuf[200]  │
   (per frame)         │   • picks a generator, holds 3–7 min      │
                       │   • morphs 60 s into the next             │
                       │     (per-RGB-channel crossfade)           │
                       │   • ~25 % chance to resurface a favourite │
                       └───────┬───────────────────────┬───────────┘
        field scene:  gen.step(uint8_t field[200])     │  object scene:
                              │ 0–255 intensity         │  gen.stepRgb(Rgb out[200], palette)
                              ▼                          │  (emits colour directly)
                       ┌──────────────────────┐         │
                       │  Colorizer           │         │
                       │   field → 256-entry  │         │
                       │   Inigo-Quilez cosine│         │
                       │   palette LUT, gamma,│         │
                       │   true black; pastel/│         │
                       │   strong types; self-│         │
                       │   crossfading (scene-│         │
                       │   independent)       │         │
                       └──────────┬───────────┘         │
                                  └──────────┬──────────┘
                                             ▼  Rgb framebuf[200]
   DISPLAY task ──────────────►  WS2812B via led_strip (RMT), master brightness
```

Two FreeRTOS tasks: **GENERATE** (priority 5) produces frames into a double buffer;
**DISPLAY** (priority 10) pushes the finished buffer to the strip. All remote actions
are funnelled onto the GENERATE task so the engine has a single mutator (no data races).

The **pattern** is seed-reproducible: a scene is described by
`{generator id, generator seed, palette seed, palette mood}` — 10 bytes — so a saved
favourite replays the exact same pattern. Colour, however, is **decoupled from scenes**
(see below), so a favourite reproduces its shape but wears whatever palette is current
when it plays (the stored `palette seed`/`mood` are no longer reapplied).

---

## The algorithm bank

Each generator is a `FieldGenerator` in `main/`. All run in fixed-point integer math
(the C3 has no FPU). There are two families.

### Field generators — organic (ids 0–10, scalar → palette)

Morphing colour/darkness fields and travelling structures that glide along the strip.

| # | Generator | What it is | Motion | Reference |
|---|-----------|-----------|--------|-----------|
| 0 | **Plasma** (`plasma`) | Sum of phase-animated sines through the palette | flowing | demoscene "plasma" |
| 1 | **ElementaryCA** (`eca`) | Wolfram 1-D cellular automata, rules 30/90/110/184, cyclic | travelling (gliders/waves) | Wolfram, *A New Kind of Science* |
| 2 | **DomainWarpNoise** (`warp`) | Integer value-noise fBm with domain warping — organic marble | flowing | [Inigo Quilez — domain warping](https://iquilezles.org/articles/warp/) |
| 3 | **JuliaOrbitTrap** (`julia`) | Animated 1-D slice through a Julia set; escape-time + orbit-trap distance | morphing | [orbit traps](https://iquilezles.org/articles/ftrapsgeometric/) |
| 4 | **Kuramoto** (`kuramoto`) | Nearest-neighbour coupled phase oscillators — self-organising phase waves | travelling | Strogatz, *From Kuramoto to Crawford* |
| 5 | **WaveRipple** (`ripple`) | 1-D discrete wave equation (leapfrog, CFL-stable), random plucks | travelling pulses | classic wave-on-a-string FD |
| 6 | **Particles** (`particles`) | Additive Gaussian light blobs with trails | travelling segments | particle system |
| 7 | **GrayScott** (`grayscott`) | Gray-Scott reaction-diffusion (Q8.8), coral/maze regimes | morphing | Pearson, Gray-Scott model |
| 8 | **FitzHughNagumo** (`fhn`) | Excitable 2-variable reaction-diffusion, sub-stepped for stiffness | travelling pulses/wave trains | FitzHugh–Nagumo model |
| 9 | **Physarum** (`physarum`) | 1-D slime-mould agents depositing on a diffusing trail | moving clumps | Jones 2010, *Physarum transport networks* |
| 10 | **Lenia** (`lenia`) | 1-D continuous cellular automaton — smooth self-propelling "gliders" | travelling creatures | Chan 2019, *Lenia* ([arXiv:1812.05433](https://arxiv.org/abs/1812.05433)) |

### Object generators — geometric (ids 11–22, true RGB)

Hard-edged "objects" with real colour that **mix in RGB** where they overlap. All share a
small substrate (`RgbBlend.h`, `GeoObject.h`, `GeoKit.*`): Q16.16 kinematics, 1-D elastic
collisions, and per-channel RGB compositing.

| # | Generator | What it is |
|---|-----------|-----------|
| 11 | **PassThroughMixers** (`geo-mixers`) | translucent blocks glide *through* each other; colours screen-mix in the overlap, then un-mix |
| 12 | **Colliders** (`geo-colliders`) | momentum blocks bounce off the ends and elastically collide; additive contacts |
| 13 | **NewtonsCradle** (`geo-cradle`) | a touching chain hands momentum end-to-end — the desk-toy, in light |
| 14 | **Billiards** (`geo-billiards`) | variable-mass blocks with proper momentum transfer (heavy barely flinch) |
| 15 | **GravityWells** (`geo-gravity`) | drifting attractors; blocks accelerate, slingshot, orbit, clump |
| 16 | **MagneticPoles** (`geo-magnets`) | ± charges attract/repel; transient chains snap together and fly apart |
| 17 | **MoireCombs** (`geo-moire`) | two block combs at different pitch → travelling moiré beat |
| 18 | **SquareInterference** (`geo-squarewave`) | summed hard square waves, each a palette colour — the crisp counterpart to Plasma |
| 19 | **KinematicPartitions** (`geo-partitions`) | coloured cells with sliding boundaries — a living tiling |
| 20 | **Mondrian** (`geo-mondrian`) | recursive subdivision into flat blocks + black gutters, slow wobble |
| 21 | **TetrisGravity** (`geo-tetris`) | pieces fall, stack, and clear when full; falling piece composites over the pile |
| 22 | **ChevronMarchers** (`geo-chevron`) | triangle-ramp objects march both ways; overlaps add into moving diamonds |

### Gated

| # | Generator | Status |
|---|-----------|--------|
| 23 | **NeuralCA** (`nca`) | compiling stub, **kept out of rotation** — needs an offline-trained int8 weight set ([Growing NCA](https://distill.pub/2020/growing-ca/), distill.pub 2020) |

**Gray-Scott reaction-diffusion** from the original engine is **repurposed** as
generator #7.

### Colour (the Colorizer)

Palettes are 256-entry LUTs from Inigo-Quilez's cosine formula
`colour(t) = a + b·cos(2π(c·t + d))` — infinite harmonious palettes from four RGB
vectors, gamma-corrected with true black at index 0. There are two **types**: *pastel*
(bright, low-amplitude) and *strong* (saturated neon). Colour is **fully decoupled from
the scenes** and runs on its own two clocks, so the displayed LUT is always a crossfade
between two generated palettes — for maximum, never-repeating variety:

- **seed reroll every 30–90 s** — keep the current type, generate a fresh random palette,
  crossfade to it over a variable **10–40 s**.
- **type switch every 2–5 min** — randomly pick pastel or strong, fresh seed, crossfade
  over 10–40 s.

Every transition snapshots the currently-displayed LUT as its source, so overlapping
changes never pop. (The old near-mono mood and the Lorenz-driven drift were removed — the
constant seed-crossfading is now the source of colour motion.)

### Scenes & morphing (the Orchestrator)

- Each **scene** (generator + seed + palette) holds for a random **3–7 minutes**.
- Transitions are a **~60 s smoothstep crossfade** between two live generators.
- About **25 %** of transitions **resurface a saved favourite** instead of a fresh
  random scene, so patterns you liked come back.

### Notes on individual generators

- **Lenia** (#10) is live with glider parameters found by `tools/lenia_search.py`
  (`R=12, μ=0.10, σ=0.06`, baked into `main/LeniaParams.h`). Re-run the search to tune.
- **NeuralCA** (#23) is a compiling stub, kept out of rotation. It needs an offline-
  trained, quantised (int8) weight set; the runtime matvec slots in without touching the
  framework.

Rotation is the contiguous id range `0 … GEN_LIVE_COUNT-1` (`GEN_LIVE_COUNT = 23` in
`main/Orchestrator.h`), so ids 0–22 rotate and the `nca` stub at id 23 stays gated. Lower
`GEN_LIVE_COUNT` to shrink rotation; the gated stub is always kept as the highest id.
With 11 organic + 12 geometric scenes, rotation is now ~half geometric — retune
`pickNext()` in `Orchestrator.cpp` if you want a different balance.

---

## Remote control (Gledopto GL-RC-002WL, ESP-NOW)

### Pairing

Hold the **ON** button on the remote **while the board powers on / resets**. The engine
scans WiFi channels 1–13 for the remote and saves its MAC + channel to NVS
(confirmed by a 3-second blue blink on the first 10 LEDs). It's remembered across
reboots; re-pair any time by holding ON at boot again.

### Button mapping

The remote sends one packet per press (no hold events), so **double-taps** (two presses
within ~700 ms) unlock a second action per button.

| Button | Single tap | Double tap |
|--------|-----------|-----------|
| **ON / OFF** | LEDs on / off | — |
| **BRIGHT +** | brightness up | **speed ×2** |
| **BRIGHT −** | brightness down | **speed ÷2** |
| **S1** | **next scene** (skip to a fresh pattern) | **colour shock** (re-roll palette) |
| **S2** | **👍 favourite** — save current scene (green flash) | — |
| **S3** | **👎 boring** — block current scene + skip (red flash) | — |
| **S4** | **play a favourite** — jump to a random saved one | — |
| **NIGHT** | *(in solid mode)* cycle **R → G → B → W** | **toggle solid-colour mode** |

Notes:
- **Favourites & blocklist** persist in NVS (namespace `chimera`). A 👍'd scene reappears
  more often; a 👎'd scene is blocklisted and skipped. A favourite replays its exact
  pattern *and* colours.
- **Solid-colour mode** (double-tap NIGHT) turns the whole strip a flat colour for use as
  plain lighting; single-tap cycles R/G/B/W; double-tap again returns to the engine.
- Brightness/speed and on/off take effect immediately; the double-tap-capable single
  actions fire ~700 ms after the tap (once the double-tap window closes).

---

## Serial output

At 115200 baud you'll see the engine narrate itself:

```
chimera: engine running
orch:   [scene] -> kuramoto          # a new pattern started
orch:   [morph] -> geo-colliders     # a 60 s crossfade into a geometric scene began
running: algorithm: geo-colliders    # heartbeat (on change + every 15 s)
palette: type=strong                 # a palette type switch (pastel/strong)
chimera: [heap] free=… min=…         # every 60 s — should stay flat
```

---

## Repository layout

```
main/                 ESP-IDF component — the whole engine
  FieldGenerator.h      generator interface (scalar step() + optional RGB stepRgb())
  MathLUT.*             fixed-point helpers + sin/gauss/gamma/smoothstep LUTs
  <FieldGen>.*          organic scalar family: Plasma, ElementaryCA, DomainWarpNoise,
                        JuliaOrbitTrap, Kuramoto, WaveRipple, Particles, GrayScott,
                        FitzHughNagumo, Physarum, Lenia, NeuralCA (gated)
  RgbBlend.h GeoObject.h GeoKit.*   geometric substrate (blend ops, Q16.16 objects,
                        splat / elastic collision)
  geo-*  (.h/.cpp)      geometric RGB family: PassThroughMixers, Colliders, NewtonsCradle,
                        Billiards, GravityWells, MagneticPoles, MoireCombs,
                        SquareInterference, KinematicPartitions, Mondrian,
                        TetrisGravity, ChevronMarchers
  Colorizer.*           self-crossfading palette engine (pastel/strong types); exposes lut()
  Orchestrator.*        scene state machine + morph + favourite resurfacing; owns colorization
  SceneStore.*          NVS favourites / blocklist
  Scene.h               reproducible scene tuple
  ReactionDiffusion.*   Gray-Scott core   LorenzAttractor.*  (legacy, unused by Colorizer)
  LedStripHal.* DisplayTask.* GenerateTask.* RemoteReceiver.* NvsStore.* hal_time.h
  config.h              LED_COUNT, LED_DATA_PIN, TARGET_FPS, …
CMakeLists.txt sdkconfig.defaults partitions.csv   ESP-IDF project files
build-only.ps1 flash.ps1 monitor.ps1               toolchain wrappers
flash.bat flash-app.bat                            esptool flashers (merged @0x0 / app-only @0x10000)
tools/lenia_search.py                              offline Lenia glider search
```

---

## Configuration quick-reference (`main/config.h`)

| Macro | Default | Meaning |
|-------|---------|---------|
| `LED_COUNT` | `200` | number of WS2812B LEDs |
| `LED_DATA_PIN` | `2` | GPIO for the LED data line |
| `TARGET_FPS` | `30` | frame rate |
| `BRIGHTNESS_DEFAULT` | `128` | initial master brightness (0–255) |
