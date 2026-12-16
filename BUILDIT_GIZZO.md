# Building Gizzo Lights (five diagonals)

Gizzo Lights is a variation on Jasper Lights with a neater strand layout. The strand is the same: 200 WS2811 LEDs, made of two 100-LED strings joined by a jumper. The frame has **five** diagonals instead of six. The strand goes round the hoop exactly once, and goes down and back up every diagonal, so each diagonal has two matching strips side by side and the hoop has a single clean pass.

**The frame is sized to fit the strand.** Every diagonal pass is exactly 14 LEDs and every stretch of hoop between points is exactly 11 LEDs, so the colors land right without changing the code.

Gizzo's M5 runs its own firmware, built with `./upload.sh --gizzo` or `./make_update.sh gizzo`. Jasper's firmware uses a different layout, so the two can't be swapped. For a short version of this guide, plus how to use the light, see [GIZZO_GUIDE.md](GIZZO_GUIDE.md). You don't need a computer to build it: the M5's test patterns show where each part of the strand goes.

## The shape

```
   Side view                           Top view (points around the hoop)

           A   hanging ring                     1
          /|\                            5  .   |   .  2
         / | \  diagonals                     \ | /
        /  |  \ A-1 ... A-5                     A
       /   |   \                              /   \
   =================  hoop                 4  .  .  3
```

- **A** is a small ring at the top that the whole thing hangs from.
- **Points 1-5** are five marks evenly spaced around the hoop, 72° apart. Number them in order around the hoop. If the numbers go the wrong way round, patterns just turn the other way.
- **Diagonals A-1 … A-5** are five cords from A down to the points. The LED strand is fastened along the cords with small zip ties.
- **Rim arcs 1-2, 2-3, 3-4, 4-5, 5-1** are the stretches of hoop between neighbouring points.

## Sizes

Everything is measured in **LED spacings**: the distance from one LED to the next on your strand. Measure it over 10 LEDs and divide by 10. The usual strand is 1.5 cm (0.59") per LED.

| | In LED spacings | At 1.5 cm per LED |
|---|---|---|
| Each rim arc, point to point along the hoop | 11 | 16.5 cm (6.5") |
| Hoop circumference | 55 | 82.5 cm (32.5") |
| Hoop diameter | 17.5 | 26.3 cm (10.3") |
| Each diagonal, A ring to hoop | 14 | 21 cm (8.3") |
| Cone height | | about 16.5 cm (6.5") |

**Best way to size the hoop:** let the strand decide. Make the hoop adjustable at first, for example with an overlapping strip held by a clamp or tape. Put the M5 on **T1 Layout** (see below), and lay the cyan part of the strand once round the hoop. That's LEDs 14-68, 55 LEDs, starting from point 1. Set the hoop so the white LED after the cyan (LED 69, which starts back up A-1) sits just past point 1 again. Then fix the hoop at that size and mark the points by counting 11 LEDs between each one: the white LEDs on the cyan show exactly where they go.

The strand covers 10 diagonal passes (each diagonal twice) and the 5 rim arcs once: 140 + 55 = 195 LEDs, with 5 spare.

## The strand's path

**A → 1 → 2 → 3 → 4 → 5 → 1 → A → 2 → A → 3 → A → 4 → A → 5 → A**

From A, the strand goes down A-1, all the way round the hoop back to point 1, and up A-1 to A. Then it goes down each other diagonal and straight back up it. The strand's input end (LED 0, which plugs into the M5) starts at A, and its far end finishes at A too.

Each straight pass between two points is a **run**. There are 15 runs, always attached in this order:

| Run | From → to | Part | LEDs | Layout color |
|---|---|---|---|---|
| 1 | A → 1 | diagonal A-1 | 0-13 | red |
| 2 | 1 → 2 | rim 1-2 | 14-24 | cyan |
| 3 | 2 → 3 | rim 2-3 | 25-35 | cyan |
| 4 | 3 → 4 | rim 3-4 | 36-46 | cyan |
| 5 | 4 → 5 | rim 4-5 | 47-57 | cyan |
| 6 | 5 → 1 | rim 5-1 | 58-68 | cyan |
| 7 | 1 → A | diagonal A-1, back up | 69-82 | red |
| 8 | A → 2 | diagonal A-2 | 83-96 | yellow |
| 9 | 2 → A | diagonal A-2, back up | 97-110 | yellow |
| 10 | A → 3 | diagonal A-3 | 111-124 | green |
| 11 | 3 → A | diagonal A-3, back up | 125-138 | green |
| 12 | A → 4 | diagonal A-4 | 139-152 | blue |
| 13 | 4 → A | diagonal A-4, back up | 153-166 | blue |
| 14 | A → 5 | diagonal A-5 | 167-180 | magenta |
| 15 | 5 → A | diagonal A-5, back up | 181-194 | magenta |
| | | *spare LEDs at A, dark* | 195-199 | |

Each diagonal has its own Layout color, and both of its passes share it, so the two strips of a pair match:

| Diagonals | A-1 red · A-2 yellow · A-3 green · A-4 blue · A-5 magenta |
|---|---|
| **Rim** | all **cyan**, with a white LED just past each point 1-5 |

The rim is one piece of strand, so it's one color all the way round. The white LEDs on it (the first LED of runs 2-6) mark where the points are.

**The jumper:** the first 100-LED string ends in run 9, 3 LEDs up from the hoop on the way back up A-2. Join the second string there, keeping the LED spacing even across the joint.

## Test patterns

Test patterns are only shown in **manual** mode, before the other patterns. Auto and night modes never show them. To get to them, hold the **Bottom** button for 1 s at a time until the screen says **MAN** (it goes Auto → Night → Manual). Manual starts on **T1 Layout**. Press the **M5** button to step to T2, then on to the normal patterns.

| # | Name | What you see | Use it to |
|---|---|---|---|
| **T1** | **Layout** | Each part of the frame in its color (table above), with the **first LED of each run white**. It doesn't move. | Size the hoop and route the strand: each white LED marks where a run starts, and each color shows which part it belongs on. |
| **T2** | **Map Check** | The whole thing red, then green, then blue (2 s each), then white dots sliding down all the diagonals together, with the rim lighting as they land. Repeats every 20 s. | Check the heights: all ten dots (two per diagonal) should move together. |

On Layout, the bottom line of the screen says **Map: standard** (the map built into the code) or **Map: tuned** (changed with a computer, see the end).

## Step by step

### 1. Build the frame

1. Size the hoop to the strand (see [Sizes](#sizes)). Mark points 1-5 on it, 11 LED spacings apart, and number them in order.
2. Tie the five diagonal cords to the A ring, each 14 LED spacings long from the ring to the hoop.
3. Tie each cord to its point on the hoop. Hang the frame from A and check that the hoop hangs level.

### 2. Set up the M5

1. Plug the strand's input end (LED 0) into the M5's Grove port and turn it on.
2. Hold **Bottom** 1 s at a time until the screen says **MAN**: it shows **T1 Layout**.
3. Turn the brightness down (Top button) so the colors are easy to tell apart without being glaring.

Leave it on Layout while you work. Layout doesn't time out to other patterns, but the M5 still turns itself off after 15 minutes without a button press. Press the M5 button to turn it back on; it comes back in manual. Press M5 until it's on T1 Layout again.

### 3. Attach the strand, run by run

Work through the runs in the table, in order, starting at A with LED 0.

1. The **white LED** of each run goes just past the point the run starts from: just below A for a run going down, or just past the point for a run along the rim or up a diagonal.
2. Lay the run's color along its part of the frame, and fasten it at both ends (see [Fastening and diffusing](#fastening-and-diffusing)).
3. The run's **last colored LED** should end just before the next point. The next white LED (the next run's start) goes just past that point.
4. Where the strand turns at a point, make the bend there, not in the middle of a color.

- **The hoop (runs 2-6):** after coming down A-1, the strand goes once round the hoop in order 1 → 2 → 3 → 4 → 5 and back to 1. It bends at each point but doesn't leave the hoop.
- **Hairpins at the hoop (runs 8-15):** at points 2-5 the strand comes down a diagonal and turns straight back up it. Lay the upward pass right alongside the downward one, so the two strips of the same color sit side by side.
- **At A:** the strand comes up one diagonal and goes straight down the next (runs 7 → 8, 9 → 10, 11 → 12 and 13 → 14). Tuck the spare LEDs at the end out of sight at A.

### Fastening and diffusing

**Fasten with small zip ties.** Use them to hold:

- the strand to the wooden hoop,
- the strips that lie side by side on a diagonal, to each other and to their cord,
- everything at the top point A.

While you're still adjusting, hold things with tape or twist ties; put the zip ties on once everything lines up. **Trim every zip tie carefully.** Cut the tail flush with flush cutters, then run a finger over each one to make sure no sharp edge is left. The light hangs over a baby, so nothing should be able to scratch.

**Diffusing (optional).** To soften the lights, you can put any sort of baby-safe tubing or sleeve around the strand, for example translucent or frosted silicone tubing. Slide tubing on before you attach the strand. It also makes the dimmest night settings look smoother.

### 4. Adjust

Look at each point in turn. Every color should start and stop exactly at points, with a white LED just past each one. Since the frame is sized to the strand, small errors are best fixed on the frame:

- **The cyan doesn't go exactly once round:** make the hoop a little bigger or smaller.
- **A diagonal's color runs past the hoop, or stops short of it:** lengthen or shorten that cord.
- **Adjust from the start:** a fix early in the strand shifts every run after it, so work from run 1 to run 15.
- **A diagonal pass has an LED to spare:** tuck it at the top by A, never at the hoop. The bottom LED of each pass should be right at the hoop.

### 5. Check

1. On **T1 Layout**, check that each diagonal is one solid color, with both of its strips the same color all the way along and no stray LEDs of another color at the ends. The rim should be cyan all the way round, with a white LED just past each point.
2. Press the M5 button to go to **T2 Map Check**. In the red, green and blue phase every LED should match; an LED showing a different color is wired with a different color order. In the dots phase, all the dots should slide down together and reach the hoop together.
3. Hold **Bottom** 1 s (twice, through Night) to go back to **AUTO**. The build is done.

## Fine-tuning with a computer (optional)

If a run can't be made to fit by adjusting the frame, the M5's map can be changed to match the strand instead. This takes a computer with a USB cable and a serial monitor (115200 baud). For example, use the Arduino IDE's Serial Monitor, set to send a line ending.

- `tune`: steps through the 15 runs. Each one lights white, with its first LED green and last LED red; set where it starts and ends. Everything else shows dimly in its Layout color. The result is saved on the M5.
- `pixel 0`, then `+` / `-`: lights the same height on every diagonal pass, to check they line up. `skip R K`: hides K LEDs at the top of diagonal run R, so its LEDs line up with the others.
- `show A-3`, `run 7`: light one part or one run.
- `map` prints the map; `reset` goes back to the standard map.

The README's [Structure map](README.md#structure-map) section explains all of these.
