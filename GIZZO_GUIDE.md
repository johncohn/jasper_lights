# Gizzo Lights: Setup and Use

A hanging cone of 200 LEDs, run by an M5StickC Plus2. A small ring **A** hangs at the top, and five cords (**diagonals A-1 … A-5**) run down to five points (**1-5**) on a hoop.

<img src="images/repo_qr.png" alt="QR code linking to github.com/johncohn/jasper_lights" width="110" align="right" class="qr">

**Code, full guides and updates:** scan the QR code, or go to [github.com/johncohn/jasper_lights](https://github.com/johncohn/jasper_lights).

## 1. Size the frame to the strand

The frame is sized to fit the LEDs, so the code doesn't need changing. Measure your strand's **LED spacing**: measure across 10 LEDs and divide by 10. It's usually 1.5 cm.

| | LED spacings | At 1.5 cm |
|---|---|---|
| Hoop, all the way round | 55 | 82.5 cm (32.5"), about 26 cm (10.3") across |
| Between points along the hoop | 11 | 16.5 cm (6.5") |
| Each diagonal, A ring to hoop | 14 | 21 cm (8.3") |

The easiest way is to let the strand set the hoop. Make the hoop adjustable at first, for example with an overlap held by a clamp. Then follow step 3 and size it so the cyan part of the strand goes exactly once round. Points 1-5 fall where the white LEDs are, 72° apart.

## 2. Set up the M5

1. Plug the strand's input end (LED 0) into the M5 and turn it on.
2. Hold **Bottom** 1 s at a time until the screen says **MAN**. It shows the test pattern **T1 Layout**.
3. Turn the brightness down with **Top** so the colors are easy to see.

## 3. Attach the strand

Start at A with LED 0 and follow the path:

**A → 1 → round the hoop (2, 3, 4, 5) → 1 → A → 2 → A → 3 → A → 4 → A → 5 → A**

So: down A-1, once round the hoop, back up A-1, then down and straight back up each other diagonal. Layout shows where each part goes:

- **Diagonals** each have their own color: A-1 red, A-2 yellow, A-3 green, A-4 blue, A-5 magenta. Both strips of a diagonal are the same color; lay the upward one right beside the downward one.
- **The hoop** is all cyan. It's 55 LEDs, exactly once round.
- **A white LED** marks the start of each stretch. It goes just past the point that stretch starts from.

Make each bend at a point, not in the middle of a color.

- If the cyan doesn't go exactly once round, adjust the hoop.
- If a diagonal's color runs past the hoop or stops short of it, adjust that cord.
- Work from LED 0 onwards.

**Fasten** the strand to the wooden hoop, the side-by-side strips of each diagonal to each other and their cord, and everything at A, using **small zip ties**. Hold things with tape until everything lines up, then zip-tie. **Trim each zip tie carefully**, flush, and feel for sharp edges: it hangs over a baby.

**Diffusing (optional):** you can put any baby-safe tubing or sleeve around the strand to soften the light, for example frosted silicone tubing. Slide it on before attaching the strand. It also makes the dimmest night settings look smoother.

The two 100-LED strings join 3 LEDs up from the hoop on the way back up A-2. The 5 spare LEDs at the end stay dark: tuck them away at A.

**Check:** press **M5** for **T2 Map Check**. It shows all red, then green, then blue, then white dots sliding down every diagonal together. Every LED should match the color, and all the dots should reach the hoop at the same time. When it looks right, hold **Bottom** 1 s twice to get to **AUTO**.

LED numbers for every stretch, and fine-tuning with a computer: [BUILDIT_GIZZO.md](BUILDIT_GIZZO.md).

## 4. Use

| Button | Press | Hold |
|---|---|---|
| **M5** (big front button) | Next pattern | 1 s, then let go: turn off |
| **Top** | Brightness (6 levels) | – |
| **Bottom** | Speed (6 levels) | 1 s: next mode |

**Modes** (shown at the top right of the screen):

- **AUTO**: a new pattern every minute.
- **NIGHT**: dim deep red, amber, orange and deep yellow patterns, with no blue light, for bedtime. A new one every 5 minutes, fading slowly. Brightness and speed go much lower here.
- **MAN** (manual): stays on one pattern. Press M5 to step through T1, T2, the day patterns 1-17 and the night patterns N1-N5.

The mode only changes when you hold Bottom. Pressing M5 in AUTO or NIGHT just skips ahead.

**On and off:** press M5 to turn on. It turns itself off after 15 minutes with no button presses. Don't hold Bottom for 6 s: that cuts the M5's power, and you then switch it back on with Bottom. Brightness, speed, mode and pattern are remembered.

## 5. Updating (Windows, nothing to install)

1. Right-click *Gizzo_Lights_Update_vX.Y.Z.zip* and choose **Extract All**.
2. Plug in the M5 with its USB-C cable.
3. Double-click **Update Gizzo Lights.bat**, press a key, and wait about a minute for **Done**.

If Windows says "Windows protected your PC", click **More info**, then **Run anyway**. If it can't find the M5, try another cable (some only charge), replug, and see the zip's *README.txt*. Settings and the LED map are kept.
