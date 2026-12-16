# Jasper Lights: User Guide

<img src="images/repo_qr.png" alt="QR code linking to github.com/johncohn/jasper_lights" width="110" align="right" class="qr">

**Code, full guides and updates:** scan the QR code, or go to [github.com/johncohn/jasper_lights](https://github.com/johncohn/jasper_lights).

## Buttons

Hold the M5 with the screen facing you and the writing upright. The big button under the screen is the **M5 button**; the two side buttons are **Top** and **Bottom**.

| Button | Press | Hold |
|---|---|---|
| **M5** (big front button) | Next pattern | **1 s**: turn off |
| **Top** | Brightness (6 levels, wraps around) | – |
| **Bottom** | Speed (6 levels, wraps around) | **1 s**: next mode: Auto → Night → Manual (switches at 1 s; let go then) |

When you've held the M5 button long enough, the screen says *Release to turn OFF*.

## Modes

Hold the Bottom button 1 s to go to the next mode. The mode shows at the top right of the screen.

- **AUTO** (daytime): a new pattern every minute.
- **NIGHT**: dim, deep red, amber, orange and deep yellow patterns only, for bedtime: no blue light, which can disturb a baby's sleep. A new one every 5 minutes, fading slowly from one to the next. In Night the Top and Bottom buttons still set brightness and speed, but all 6 levels are much dimmer and slower than in the day: level 1 is barely glowing and level 1 speed is very slow.
- **MAN** (manual): stays on one pattern. It starts on the test patterns (T1, T2, see below). Press the M5 button to step through to the day patterns (1-17) and then the night ones (N1-N5).

Pressing the M5 button in auto or night skips to the next pattern and stays in that mode. The mode only changes when you hold the Bottom button. It's remembered when the lights are turned off and on.

## Turning off and on

- **Off**: hold the M5 button for 1 s, then let go. The lights and screen go dark.
- **Auto-off**: after 15 minutes with no button presses it turns off by itself.
- **On**: press the M5 button.

Don't hold the Bottom button for 6 s or more: it is also the M5's power switch, so that turns the M5 off completely, and it has to be switched on again with the Bottom button.

## Screen

- Top line: *Jasper Lights*, and the mode: **AUTO** (green), **NIGHT** (red) or **MAN** (orange)
- The pattern's number and name
- **Bright** and **Speed**: one box per level, filled up to the current one

## Patterns

Always in this order. **Bold** ones are black & white.

1 Solid · **2 Cone Stripes** · 3 Rainbow Spiral · **4 Starry Night** · 5 Falling Rings · 6 Rainbow · **7 Pinwheel** · 8 Ripples · **9 White Comet** · 10 Rising Rainbow · **11 B&W Stripes** · 12 Slow Orbit · 13 Breathe · **14 B&W Spiral** · 15 Sine Chase · **16 Strings & Ring** · 17 Pastel Twinkle

**Night** (dim reds, ambers, oranges and deep yellows): N1 Ember Breathe · N2 Ember Twinkle · N3 Amber Orbit · N4 Amber Ripples · N5 Falling Embers

## Test patterns (manual mode only)

These are for building or checking the light; auto and night never show them. See [BUILDIT.md](BUILDIT.md) for how to use them.

- **T1 Layout**: each part of the frame in its own still color, with a white light where each stretch of the strand starts. Holding the **Top** button 3 s here switches the hoop size (9.5" or 10.5", shown at the bottom of the screen). Only do this when building a new one.
- **T2 Map Check**: red, green, blue, then white dots sliding down.

## Fastening and diffusing the lights

- **Fasten with small zip ties.** Use them to hold the strand to the wooden hoop, the strips that lie side by side on a diagonal to each other and their cord, and everything at the top point A. **Trim each zip tie carefully**: cut it flush and feel for sharp edges, since the light hangs over a baby. See [BUILDIT.md](BUILDIT.md) for the full build.
- **Diffusing (optional).** You can put any baby-safe tubing or sleeve around the strand to soften the light, for example frosted silicone tubing. It also makes the dimmest night settings look smoother.

## Remembered settings

Brightness, speed, the mode and the current pattern are remembered when it's turned off or loses power.

## Updating the software (Windows)

New versions come as a zip file, *Jasper_Lights_Update_vX.Y.Z.zip*. Nothing needs to be installed.

1. Right-click the zip and choose **Extract All**. It won't run from inside the zip.
2. Plug the M5 into the laptop with its USB-C cable.
3. In the extracted folder, double-click **Update Jasper Lights.bat**.
4. Press a key when it asks, and wait about a minute until it says **Done**. The M5 restarts by itself.

Brightness, speed, the mode and the LED layout are kept.

If something goes wrong:

- **"Windows protected your PC"**: click **More info**, then **Run anyway**. Windows shows this for files that came from the internet.
- **It can't find the M5**:
  - Try another USB cable; some only charge.
  - Unplug the M5, plug it back in and run the updater again.
  - If it still isn't found, install the driver linked in the zip's *README.txt* (rarely needed on Windows 10 and 11).
