# Gizzo Lights: Setup and Use

A hanging cone of 200 LEDs, run by an M5StickC Plus2. A small ring **A** hangs at the top, and five cords (**diagonals A-1 … A-5**) run down to five points (**1-5**) on a hoop.

<img src="images/repo_qr.png" alt="QR code linking to github.com/johncohn/jasper_lights" width="110" align="right" class="qr">

**Code, full guides and updates:** scan the QR code, or go to [github.com/johncohn/jasper_lights](https://github.com/johncohn/jasper_lights).

## 1. Build the frame

| | 9.5" hoop | 10.5" hoop |
|---|---|---|
| Points 1-5, 72° apart | about 6" apart along the hoop | about 6.6" apart |
| Each diagonal, A ring to hoop | about 7" | 6.5" |

Number the points in order around the hoop. Tie the five cords from the A ring to the points, then hang it from A and check the hoop hangs level.

## 2. Set up the M5

1. Plug the strand's input end (LED 0) into the M5 and turn it on.
2. Hold **Bottom** 1 s at a time until the screen says **MAN**. It shows the test pattern **T1 Layout**.
3. The bottom line of the screen shows the hoop size. If it's wrong, hold **Top** 3 s to switch between 9.5" and 10.5".
4. Turn the brightness down with **Top** so the colors are easy to see.

## 3. Attach the strand

Start at A with LED 0 and follow the path:

**A → 1 → round the hoop (2, 3, 4, 5) → 1 → A → 2 → A → 3 → A → 4 → A → 5 → A**

So: down A-1, once round the hoop, back up A-1, then down and straight back up each other diagonal. Layout shows where each part goes:

- **Diagonals** each have their own color: A-1 red, A-2 yellow, A-3 green, A-4 blue, A-5 magenta. Both strips of a diagonal are the same color; lay the upward one right beside the downward one.
- **The hoop** is all cyan.
- **A white LED** marks the start of each stretch. It goes just past the point that stretch starts from.

Make each bend at a point, not in the middle of a color. If a color runs past its point, tighten the strand before it, or bunch the extra up near A, where it's hidden. If a color stops short of its point, loosen it. Work from LED 0 onwards. The two 100-LED strings join partway up A-2, on the way back up. The few spare LEDs at the end stay dark: tuck them away at A.

**Check:** press **M5** for **T2 Map Check**. It shows all red, then green, then blue, then white dots sliding down every diagonal together. Every LED should match the color, and all the dots should reach the hoop at the same time. When it looks right, hold **Bottom** 1 s twice to get to **AUTO**.

More detail, LED numbers and fine-tuning with a computer: [BUILDIT_GIZZO.md](BUILDIT_GIZZO.md).

## 4. Use

| Button | Press | Hold |
|---|---|---|
| **M5** (big front button) | Next pattern | 1 s, then let go: turn off |
| **Top** | Brightness (6 levels) | 3 s, on T1 Layout only: switch hoop size |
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
