# Jasper Lights

LED controller for an M5StickC Plus2 driving a 200-LED WS2811 strand wrapped around a hanging ring structure (see [Structure map](#structure-map)). Derived from `m5lights_v1`, without the sound detection, ESP-NOW sync and Fluffy/E1.31 code.

## Use

Short version for everyday use: [USER_GUIDE.md](USER_GUIDE.md). Building a new copy (on a 10.5" hoop): [BUILDIT.md](BUILDIT.md).

There are three modes, shown at the top right of the screen:

- **AUTO**: the day patterns, a new one every minute (`AUTO_PATTERN_MS`), always in the same order (numbered on the screen).
- **NIGHT**: the night patterns (deep red and amber, dim; see [Night mode](#night-mode)), a new one every 5 minutes (`NIGHT_PATTERN_MS`).
- **MAN** (manual): stays on one pattern. The M5 button steps through every pattern: test, day and night. Switching to manual starts on **T1 Layout**.

Only holding the Bottom button changes the mode. The mode is saved, so a restart or turning off and on keeps it. The automatic pattern changes in auto and night cross-fade (1.5 s, or 8 s for night patterns); changes made by hand (M5 button, mode change, serial `next` / `pattern`) switch at once.

- **A button** (big front M5 button) does everything important:
  - **Short press**: next pattern. It stays in the same mode; in auto and night, the time on the new pattern starts over.
  - **Hold 1 s** and release: turn **off** (LEDs dark, screen off, ESP32 in deep sleep). Once it's held long enough the screen says *Release to turn OFF*.
  - **Press while off**: turn back on.
- **Top button** (side button nearest the top, holding the M5 with the screen facing you and the writing upright): cycle through 6 brightness levels (4, 8, 15, 25, 40, 60), then back to the lowest. Starts at level 4 (25). On the Layout test pattern, **hold 3 s** to switch the map between the 9.5" and 10.5" hoop (see [Hoop sizes](#hoop-sizes)).
- **Bottom button** (the other side button; also the M5's power button): **hold 1 s** to go to the next mode: **Auto → Night → Manual → Auto**. It switches (and the screen shows the new mode) as soon as 1 s is reached, so there's no reason to keep holding toward the ~6 s hardware power-off. Short press: cycle through 6 speed levels: 0.4x, 1x, 2x, 3.5x, 6x, 10x. Starts at level 2 (1x, the speed the patterns were designed at). Every pattern scales its motion by this, except the cross-fade and Map Check. Holding it ~6 s still turns the M5 off in hardware.

The screen shows the current pattern, and brightness and speed as rows of boxes.

It **turns itself off after 15 minutes** without button presses or serial commands (`AUTO_OFF_MS`).

Brightness, speed, the current pattern and the mode are saved in flash whenever they change and restored at power-up or when turned back on. At startup the serial monitor shows why it restarted (`esp_reset_reason()`: 1 power on, 4 crash, 8 woken from off, 9 brownout).

Off is a deep sleep. It keeps the M5's power-hold pin on, so the M5 wakes with the A button instead of needing the Bottom (power) button. The Plus2 can't switch off its 5V output in software, so the LED strip stays powered (dark) while off and its idle current is the main battery drain.

## Serial control

The serial monitor (115200 baud) takes the same controls as the buttons: `power on`, `power off`, `next`, `auto`, `night`, `manual`, `pattern N` (the number on the screen: `1`-`17`, `N1`-`N5` or `T1`-`T2`) or `pattern NAME`, `bright N` / `+` / `-`, `speed N` / `+` / `-` (levels 1-6). Anything but `power off` also turns the lights on. See `handleControl()`.

## WiFi remote control (built, but turned off)

`wifi_remote.ino` adds WiFi (a setup hotspot), remote control over MQTT (EMQX Cloud) and Google Home. It's **turned off** because WiFi made the LEDs glitch (green flashes, stutters), even with the LED driver's buffer at its maximum and the strip sent only once per frame. It's only compiled in when `secrets.h` exists; that file is now `secrets.h.off`. The Cloud Run / Google Home server side was not kept.

With it on: the Top button held 3 s opens a **Jasper Lights Setup** hotspot for choosing the home network; the screen's bottom right shows the connection status; "off" becomes a soft off that keeps listening (deep sleep below 3.65 V on battery, `LOW_BATTERY_MV`); and the serial commands above also arrive over MQTT on `jasperlights/cmd` (state goes out, retained, on `jasperlights/state`, `jasperlights/patterns` and `jasperlights/online`). Serial `wifi`, `wifi setup` and `wifi forget` manage it.

## Patterns

| # | Name           | Description                                        |
|---|----------------|----------------------------------------------------|
| T1 | Layout        | Test, manual only: each string and ring arc in its own fixed color (the same on every pass of the strand), the first LED of each run white. For routing the strand on a new build |
| T2 | Map Check     | Test, manual only: red/green/blue, then white dots moving down all strings together |
| 1 | Solid          | Whole strand fades slowly through the rainbow      |
| 2 | Cone Stripes   | Black & white: soft white bands drifting down (sometimes up) all strings; the ring glows as each arrives |
| 3 | Rainbow Spiral | Rainbow around the ring, twisting up the strings, slowly turning |
| 4 | Starry Night   | White stars slowly fading in and out on black      |
| 5 | Falling Rings  | A ring of light slowly slides down all six strings at once and lands on the wooden ring (sometimes rises instead) |
| 6 | Rainbow        | Rotating rainbow across the strand                 |
| 7 | Pinwheel       | Black & white: every other string white, the white slowly rotating around |
| 8 | Ripples        | Soft pastel waves drifting down the strings; the ring glows as each arrives |
| 9 | White Comet    | 1-3 white comets with soft tails gliding slowly on black |
| 10 | Rising Rainbow | Rainbow from A to the ring, drifting slowly up all strings together |
| 11 | B&W Stripes    | Wide black & white stripes drifting slowly         |
| 12 | Slow Orbit     | One or two soft pastel glows circling the structure, lighting each string as they pass |
| 13 | Breathe        | Whole strand gently breathing a soft pastel color  |
| 14 | B&W Spiral     | Black & white: stripes twisting down the strings like a barber pole, slowly turning |
| 15 | Sine Chase     | One color in waves with dark gaps, moving along    |
| 16 | Strings & Ring | Black & white: strings and ring slowly trade places, one white while the other is dark |
| 17 | Pastel Twinkle | Soft pastel lights slowly fading in and out on black |

The order is `patternList[]` in the code.

Cone Stripes, Rainbow Spiral, Falling Rings, Pinwheel, Ripples, Rising Rainbow, Slow Orbit, B&W Spiral and Strings & Ring use the structure map; the others treat the strand as one long line. The black & white ones are high contrast, which newborns see best.

Each entry in `patternList[]` is `DAY` (the default), `NIGHT` or `TEST`. Auto plays the day ones, night the night ones, and manual all of them. Switching to auto or night from a pattern that mode doesn't play goes to its first one. The test patterns come first, so manual starts on T1 Layout; their use is described in [BUILDIT.md](BUILDIT.md).

### Night mode

Asked for by Jasper's parents for his room at night: colors around RGB (60, 15, 0), meaning deep reds and ambers (oranges and deep yellows added for variety), at a PWM duty of about 8-20%. Blue light, and to a lesser extent green, disturbs an infant's sleep rhythm (it suppresses melatonin); dim red and amber disturb it least.

| # | Name           | Description                                        |
|---|----------------|----------------------------------------------------|
| N1 | Ember Breathe  | Whole strand slowly breathing (~6 s), drifting between red, amber, orange and deep yellow |
| N2 | Ember Twinkle  | Red, amber, orange and deep yellow embers slowly fading in and out on black |
| N3 | Amber Orbit    | One or two soft glows circling the structure, their colors drifting between red and deep orange |
| N4 | Amber Ripples  | Slow waves drifting down the strings, orange at one end turning red at the other, slowly swapping |
| N5 | Falling Embers | A ring of ember light slowly sliding down all strings onto the ring |

- **Colors**: `emberColor(warmth, v)` makes everything. Blue is always 0. Warmth 0 is pure red, about 105 is amber with green at 1/4 of red at the LEDs (their 60:15), and 255 is a deep yellow-orange (green at 60% of red). Night patterns get full color correction at every brightness (day patterns fade it in, see [Smooth fades](#smooth-fades)); without it, dim ambers looked yellow.
- **Brightness**: night patterns use `nightBrightnessLevels[]` instead of the day levels: 4-58, so the brightest LEDs are on about 1.5, 2.5, 4, 7, 12 or 20% of the time. The Top button picks among these, at the same level number as by day. (Full pattern value tops out at 225/255 after gamma, so duty = level × 225 / 255².) At the dimmest levels each LED has only a few steps, so green can only be 0, 1 or 2 steps: colors come out as a few distinct shades (red, orange, yellow), and an LED fading in or out may change shade in its lowest steps.
- **Speed**: night patterns use `nightSpeedLevels[]`: 0.25x to 3.5x of their design speed, which is already slow (a 6 s breath, a 35 s orbit), so even the fastest stays gentle.
- **No jumps**: automatic cross-fades to or from a night pattern take 8 s (`NIGHT_FADE_DURATION_MS`); a new one starting mid-fade fades from what's showing. Night colors round green *down* at the LED (`showLeds()`): green looks far brighter than red, so at the first step or two a green rounded up to match red looked green rather than orange. Brightness changes, including between day and night levels, ease in over about a second (`brightSmooth`). Moving glows and waves are tracked in fractions of an LED, so they glide.

Each time a pattern is selected it picks new random speed, direction and spacing.

### Smooth fades

The LEDs only have 256 steps per color, and at low brightness only a couple of dozen of those are used, so fades can stair-step. Patterns write 0-255 values on a perceptual scale into `leds[]`, and `showLeds()` turns them into light at 16-bit precision (smooth gamma curve, color correction, brightness level) before rounding to the LED's steps. Rounding uses spatial dithering: each LED has its own fixed threshold (evenly spread, in random order along the strand), so at a value of 3.4 steps about 40% of the LEDs show 4 and the rest show 3. In a fade, LEDs step up one at a time instead of all together, so large areas brighten smoothly, and since each LED changes only once per step nothing flickers. `HYSTERESIS` keeps an LED from chattering if its value hovers at its threshold. Only each LED's brightest channel is rounded this way; the other two are set in proportion, so all three step together and fading whites don't flash red or blue at their edges. Color correction fades in from none at the lowest step to full at `FULL_CORRECTION_LEVEL` (8), because at the bottom few steps it can't be represented and just tints whites lavender. (Time-based dithering was tried and dropped: it made dim pixels flicker.) Type `fps` in the serial monitor to see the strip refresh rate.

Moving patterns (White Comet, Falling Rings, Map Check) also track positions in 1/16ths of an LED and fade each LED in just ahead of the moving edge, so motion glides between LEDs instead of stepping.

## Structure map

The strand hangs on a cone: a small hanging ring **A** at the top, six strings **A-1 … A-6** down to six equally spaced points **1 … 6** on a wooden ring (~9.5" outside diameter, strings ~7"). LEDs are 1.5 cm apart. The ring arcs between points are **1-2, 2-3, 3-4, 4-5, 5-6, 6-1**.

The strand runs `A → 5 → 4 → 3 → A → 4 → 3 → 2 → 1 → A → 2 → 1 → 6 → 5 → A → 6 → 1 → 2 → 3`, with a jumper at A between LEDs 99 and 100. That covers A-5, 3-4, 2-3 and 6-1 twice and 1-2 three times; the other segments once. LEDs 197-199 are past the end of the structure (after point 3) and are not mapped, so structure patterns leave them dark. Each pass along one segment is a *run* in `defaultRuns[]`, with its first and last LED index, plus (for strings) a `skip` count of hidden LEDs at the top. `buildMap()` turns the runs into per-LED data that patterns can use:

| Array        | Meaning |
|--------------|---------|
| `ledSeg[]`   | Segment: 0-5 = strings A-1..A-6, 6-11 = arcs 1-2..6-1 (`SEG_NONE` if unmapped) |
| `ledPos[]`   | 0-255 along the segment: strings from A down, arcs from the lower point (6-1 from 6) |
| `ledDown[]`  | 0 at A, 255 at the wooden ring |
| `ledAngle[]` | 0-255 around the ring, point 1 = 0 |

Patterns should check `ledSeg[i] == SEG_NONE` and leave those LEDs black. Doubled segments get the same values on every copy, so they look like one segment.

Layout colors (`segmentColor()`): strings A-1..A-6 are red, yellow, green, cyan, blue, magenta; arcs 1-2..6-1 are azure, violet, pink, orange, lime, spring green. Each arc's hue is opposite, on the color wheel, to the midpoint of its two strings, so it contrasts with both.

### Tuning the map

`defaultRuns[]` holds the map as tuned on the real structure (2026-09-26), including skips of -2 on A-3 and -3 on A-6. If the LEDs are moved or re-hung, re-tune: open the serial monitor (115200 baud, with a line ending) and type `tune`. For each run, in strand order:

- The run is lit white, its **first LED green** and **last LED red**. Everything else shows dimly in its Layout color.
- **Enter** or `y` (or the A button): accept and go to the next run
- `s N` / `e N`: set the start / end LED. `N M`: set both.
- `b`: back one run, `q`: finish early

Changing a run's end also moves the next run's start if they were touching (and the same for start). When you finish, the map is saved to flash and printed as C code; paste it over `defaultRuns[]` to make it permanent. A saved map overrides `defaultRuns[]` until you type `reset`.

### Hoop sizes

`defaultRuns[]` is the map for the original 9.5" ring. `hoop105Runs[]` is a starting map for a copy on a 10.5" hoop with 6.5" strings, the same strand path with 13 LEDs per string and 10 per arc (planned, not yet tuned on a real build; see [BUILDIT.md](BUILDIT.md)). Switch with serial `hoop 10.5` / `hoop 9.5` (`hoop` shows which is in use), or hold the Top button 3 s while T1 Layout is showing. Either saves the chosen map to flash, replacing any tuned map; `hoop 9.5` is the same as `reset`. After switching, tune as usual.

Serial commands outside tuning: the controls under [Serial control](#serial-control) (`next`, `speed N`, `bright +`, …), `fps` (strip refresh rate), `tune`, `map` (print the current map as C code), `reset` (forget the saved map and use `defaultRuns[]`), `hoop 10.5` / `hoop 9.5` / `hoop`.

### Gizzo's light (five diagonals)

The same code also builds **Gizzo Lights**, a five-diagonal variation with a neater strand path: `A → 1 → 2 → 3 → 4 → 5 → 1 → A → 2 → A → 3 → A → 4 → A → 5 → A`. The strand goes once round the ring and down and back up every diagonal, so each diagonal has two matching strips and the ring has no overlaps. Building with `-DGIZZO` (`./upload.sh --gizzo`, `./make_update.sh gizzo`) sets `NUM_POINTS` to 5, the name on the screen to *Gizzo Lights*, and selects Gizzo's run table: 15 runs, 14 LEDs per diagonal pass and 11 per ring arc (195 LEDs). Gizzo's frame is sized to fit the strand (hoop 55 LED spacings round, diagonals 14), so there is one map and no hoop-size switch. It also uses Gizzo's Layout colors (`segmentHues[]`: one color per diagonal, and the whole ring cyan, since it's one pass with no overlaps) and two white wedges in Pinwheel. The map is tested on an M5 but not yet on a real build. Without the flag the build is Jasper's, unchanged. The short build-and-use guide is [GIZZO_GUIDE.md](GIZZO_GUIDE.md) (PDF: `Gizzo_Lights_Setup_and_Use.pdf`); the detailed build guide is [BUILDIT_GIZZO.md](BUILDIT_GIZZO.md).

### Checking the map

- `show A-5` / `show 1-2`: lights every run covering that segment in white, with **green at the segment's start** and **red at its end** as the map understands them. Strings start at the top (A); ring arcs start at the lower-numbered point (6-1 starts at 6). A run with green at the wrong end is mapped backwards. The serial monitor lists each lit run and its LEDs.
- `run N`: lights just run N (1-18), the same way.
- `pixel N`: lights slot N from the top (0 = top) on every string, including both A-5 strips, to check they line up. `+` / `-` step down / up. The listing shows each string's run number, LED count and skip.
- `skip R K`: hides the top K LEDs of string run R (they stay dark), spacing the rest from A down to the ring; the bottom LED never moves. Negative K leaves a gap at the top instead. Saved to flash immediately. Use it when strings have extra LEDs bunched up at the hanging ring, so heights line up across strings. Each A-5 strip is its own run (1 and 14), so each gets its own skip. At 1.5 cm spacing a 7" string shows about 12 LEDs.
- `off` or the A button: back to the patterns.

If you've lost track of which point is which, `show A-1`, `show A-2`, … find the points and which way the numbers go around the ring.

## Updating someone else's M5 (Windows, nothing to install)

`./make_update.sh` builds `dist/Jasper_Lights_Update_v<version>.zip` (`./make_update.sh gizzo` builds `Gizzo_Lights_Update_v<version>.zip`) (git ignores `dist/`). It holds Espressif's standalone `esptool.exe` (v4.8.1, downloaded once), the four firmware files, the user guide PDF and `Update Jasper Lights.bat`; the batch file and the README inside come from `updater/`. `./make_guides.sh` regenerates PDFs of all the docs: `Jasper_Light_USER_GUIDE.pdf` from `USER_GUIDE.md`, `Gizzo_Lights_Setup_and_Use.pdf` from `GIZZO_GUIDE.md`, and `BUILDIT.pdf`, `BUILDIT_GIZZO.pdf` and `README.pdf`. Links between docs point to GitHub, so they work from a PDF. Both have a QR code (`images/repo_qr.png`) linking to this repo. The recipient unzips it, plugs in the M5 and double-clicks the batch file. It finds the M5's USB port (CH9102 chip) with PowerShell, falling back to esptool's own search, and flashes at 1500000 baud, retrying at 115200. (921600 garbled on the CH9102.) It writes only the bootloader, partition table, boot_app0 and program, at the same addresses as an Arduino upload, so the saved settings and LED map in NVS are kept. Tested on a Mac with the same files and esptool command; not yet on Windows.

## Hardware config (top of `jasper_lights.ino`)

| Setting      | Default | Notes                                   |
|--------------|---------|-----------------------------------------|
| `LED_PIN`    | 32      | Grove port data pin                     |
| `NUM_LEDS`   | 200     |                                         |
| `brightnessLevels[]` | 4, 8, 15, 25, 40, 60 | 25 was the m5lights_v1 value, kept low for M5Stick 5V power stability. The top levels draw much more current. |
| `CHIPSET`    | WS2811  |                                         |
| `COLOR_ORDER`| GRB     |                                         |

## Adding a pattern

Write a `void myPattern(bool reset)` function that fills `leds[]` (and picks new parameters when `reset` is true). Advance its animation with `speedStep(step, carry)` rather than adding `step` directly, so it follows the speed setting; keep one `static int carry` per animated variable. Then add it, with its name, to `patternList[]`. Use `gammaRGB(r, g, b)` for colors (the gamma curve itself is applied in `showLeds()`).

Structure patterns use `ledSeg[]`, `ledPos[]`, `ledDown[]` and `ledAngle[]` (see above). For example, `fallingRings()` lights each LED by its `ledDown[]`, so a band moves down all six strings at once and reaches the ring together.

Note: the Arduino builder auto-generates function prototypes near the top of the file. A function that takes a struct defined in the sketch (like `twinkle(TwinkleState&, ...)`) needs its own prototype right after the struct, or it won't compile.

## Build

Board: **M5StickCPlus2** (`m5stack:esp32:m5stack_stickc_plus2`). Libraries: M5StickCPlus2, FastLED, and (only with WiFi on) WiFiManager (tzapu), PubSubClient and ArduinoJson.

```
jasper_lights/upload.sh             # build and upload (finds the M5's port)
jasper_lights/upload.sh --compile   # build only
jasper_lights/upload.sh --gizzo     # Gizzo's five-diagonal light (also --gizzo --compile)
arduino-cli monitor -p /dev/cu.usbserial-XXXX -c baudrate=115200
```

`upload.sh` passes compiler flags that give FastLED's LED driver its full buffer (8 RMT blocks), which matters if WiFi is ever turned back on. The Arduino IDE's Upload button can't pass them (the sketch prints a warning), but without WiFi the IDE works too.

Close the serial monitor before uploading; it holds the port.
