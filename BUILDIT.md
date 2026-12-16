# Building a Jasper Lights on a 10.5" hoop

These steps build a new copy of the hanging light on a **10.5" hoop**, using the same 200-LED WS2811 strand: two 100-LED strings joined at the top by a jumper. The original is on a 9.5" ring. You don't need a computer: the M5 has test patterns that show where each part of the strand should go, and its buttons pick the 10.5" layout.

## The shape

```
   Side view                           Top view (points around the hoop)

           A   hanging ring                    1
          /|\                            6  .  |  .  2
         / | \  diagonals                     \ | /
        /  |  \ A-1 ... A-6                    A
       /   |   \                              / | \
   =================  10.5" hoop        5  .  |  .  3
                                               4
```

- **A** is a small ring at the top that the whole thing hangs from.
- **Points 1-6** are six marks evenly spaced around the hoop, 60° apart, about **5.5"** apart along the hoop. Number them in order around the hoop. If the numbers go the wrong way round, patterns just turn the other way.
- **Diagonals A-1 … A-6** are six cords from A down to the points, each **6.5"** long from the A ring to the hoop. That makes a shallow cone about 4" tall. The LED strand is fastened along the cords with small zip ties.
- **Rim arcs 1-2, 2-3, 3-4, 4-5, 5-6, 6-1** are the stretches of hoop between neighbouring points.

The diagonals are only a little longer than the hoop's radius (5.25") because the strand has to cover everything: 7 passes down or up a diagonal and 11 passes along the rim. At 10 LEDs per rim arc and 13 per diagonal, that uses 199 of the 200 LEDs. Longer diagonals (a taller cone) would need a longer strand.

## The strand's path

The strand is one long line, so it covers some parts more than once, lying side by side with itself. Each straight pass between two points is a **run**. There are 18 runs, always attached in this order. The strand's input end (LED 0, which plugs into the M5) starts at A.

| Run | From → to | Part | LEDs | Count | Layout color |
|---|---|---|---|---|---|
| 1 | A → 5 | diagonal A-5 | 0-12 | 13 | blue |
| 2 | 5 → 4 | rim 4-5 | 13-22 | 10 | orange |
| 3 | 4 → 3 | rim 3-4 | 23-32 | 10 | pink |
| 4 | 3 → A | diagonal A-3 | 33-44 | 12 | green |
| 5 | A → 4 | diagonal A-4 | 45-57 | 13 | cyan |
| 6 | 4 → 3 | rim 3-4 (2nd time) | 58-67 | 10 | pink |
| 7 | 3 → 2 | rim 2-3 | 68-77 | 10 | violet |
| 8 | 2 → 1 | rim 1-2 | 78-87 | 10 | azure |
| 9 | 1 → A | diagonal A-1 | 88-99 | 12 | red |
| | | *jumper at A: end of the first 100-LED string, start of the second* | | | |
| 10 | A → 2 | diagonal A-2 | 100-112 | 13 | yellow |
| 11 | 2 → 1 | rim 1-2 (2nd time) | 113-122 | 10 | azure |
| 12 | 1 → 6 | rim 6-1 | 123-132 | 10 | spring green |
| 13 | 6 → 5 | rim 5-6 | 133-142 | 10 | lime |
| 14 | 5 → A | diagonal A-5 (2nd time) | 143-155 | 13 | blue |
| 15 | A → 6 | diagonal A-6 | 156-168 | 13 | magenta |
| 16 | 6 → 1 | rim 6-1 (2nd time) | 169-178 | 10 | spring green |
| 17 | 1 → 2 | rim 1-2 (3rd time) | 179-188 | 10 | azure |
| 18 | 2 → 3 | rim 2-3 (2nd time) | 189-198 | 10 | violet |
| | | *LED 199: spare, past point 3, stays dark* | | | |

Every part of the frame has its own Layout color, the same on each pass of the strand over it:

| Diagonals | A-1 red · A-2 yellow · A-3 green · A-4 cyan · A-5 blue · A-6 magenta |
|---|---|
| **Rim arcs** | 1-2 azure · 2-3 violet · 3-4 pink · 4-5 orange · 5-6 lime · 6-1 spring green |

Each rim arc's color is chosen to clash with both diagonals it meets, so a bend at a point always shows as a change of color.

In short: **A → 5 → 4 → 3 → A → 4 → 3 → 2 → 1 → A**, jumper, **A → 2 → 1 → 6 → 5 → A → 6 → 1 → 2 → 3**.

Diagonals A-3 and A-1 get 12 LEDs instead of 13, because the first string has exactly 100 LEDs. Leave a one-LED gap at the top so their LEDs line up with the other diagonals.

## Test patterns

Test patterns are only shown in **manual** mode, before the other patterns. Auto and night modes never show them. To get to them, hold the **Bottom** button for 1 s at a time until the screen says **MAN** (it goes Auto → Night → Manual). Manual starts on **T1 Layout**. Press the **M5** button to step to T2, then on to the normal patterns.

| # | Name | What you see | Use it to |
|---|---|---|---|
| **T1** | **Layout** | Each part of the frame in its own solid color (table above), the same on every pass, with the **first LED of each run white**. It doesn't move. | Route the strand: each white LED marks where a run starts, and each color shows which part it belongs on. |
| **T2** | **Map Check** | The whole thing red, then green, then blue (2 s each), then white dots sliding down all six diagonals together, with the rim lighting as they land. Repeats every 20 s. | Check the heights: all the dots should move together, including both passes on A-5. |

### Choosing the hoop size

The M5 needs to know it's on a 10.5" hoop. Do this once; it's remembered.

1. Hold **Bottom** 1 s at a time until the screen says **MAN**. It shows **T1 Layout**, and its bottom line shows the hoop size: **Hoop 9.5"** or **Hoop 10.5"**.
2. Hold the **Top** button for **3 s**. The hoop size switches between 9.5" and 10.5", and the Layout colors move to match.

Each hoop size has its own LED counts, so the Layout pattern always shows where the runs go for the hoop it's set to.

## Step by step

### 1. Build the frame

1. Mark points 1-6 on the hoop, 60° apart (about 5.5" apart along the hoop), and number them in order.
2. Tie the six diagonal cords to the A ring, each 6.5" long from the ring.
3. Tie each cord to its point on the hoop. Hang the frame from A and check that the hoop hangs level.

### 2. Set up the M5

1. Plug the strand's input end (LED 0) into the M5's Grove port and turn it on.
2. Choose the 10.5" hoop (see above). Leave it on **T1 Layout**.
3. Turn the brightness down (Top button) so the colors are easy to tell apart without being glaring.

Leave it on Layout while you work. Layout doesn't time out to other patterns, but the M5 still turns itself off after 15 minutes without a button press. Press the M5 button to turn it back on; it comes back in manual. Press M5 until it's on T1 Layout again.

### 3. Attach the strand, run by run

Work through the runs in the table, in order, starting at A with LED 0.

1. The **white LED** of each run goes just past the point the run starts from: just below A for a run going down, or just past the point for a run along the rim or up a diagonal.
2. Lay the run's color along its part of the frame, and fasten it at both ends (see [Fastening and diffusing](#fastening-and-diffusing)).
3. The run's **last colored LED** should end just before the next point. The next white LED (the next run's start) goes just past that point.
4. Where the strand turns at a point, make the bend there, not in the middle of a color.

At **A**, the strand comes up one diagonal and goes straight down the next (runs 4 → 5, 9 → 10 and 14 → 15). After run 9, the first string ends at A: connect the second string with the jumper there, so run 10 starts at the top of A-2.

Where a part is covered more than once (A-5, and the rim arcs 1-2, 2-3, 3-4 and 6-1), lay the later pass right alongside the earlier one.

### Fastening and diffusing

**Fasten with small zip ties.** Use them to hold:

- the strand to the wooden hoop,
- the strips that lie side by side on a diagonal, to each other and to their cord,
- everything at the top point A.

While you're still adjusting, hold things with tape or twist ties; put the zip ties on once everything lines up. **Trim every zip tie carefully.** Cut the tail flush with flush cutters, then run a finger over each one to make sure no sharp edge is left. The light hangs over a baby, so nothing should be able to scratch.

**Diffusing (optional).** To soften the lights, you can put any sort of baby-safe tubing or sleeve around the strand, for example translucent or frosted silicone tubing. Slide tubing on before you attach the strand. It also makes the dimmest night settings look smoother.

### 4. Adjust

Look at each point in turn. Every color should start and stop exactly at points, with a white LED just past each one.

- **A color runs past its point**: the strand is too slack before it. Pull the earlier runs tighter, or bunch the extra up near A, where it's hidden.
- **A color stops short of its point**: the strand is too tight before it. Give the earlier runs a little more slack.
- **Adjust from the start**: a fix early in the strand shifts every run after it, so work from run 1 to run 18.
- **Extra LEDs on a diagonal**: tuck them at the top by A, never at the hoop. The bottom LED of each diagonal should be right at the hoop.

### 5. Check

1. On **T1 Layout**, check every diagonal and rim arc is one solid color between white LEDs, with no stray LEDs of another color at its ends. A-5 should be blue along both passes, and rim 1-2 azure along all three.
2. Press the M5 button to go to **T2 Map Check**. In the red, green and blue phase every LED should match; an LED showing a different color is wired with a different color order. In the dots phase, the six dots should slide down together and reach the hoop together.
3. Hold **Bottom** 1 s (twice, through Night) to go back to **AUTO**. The build is done.

## Fine-tuning with a computer (optional)

If a run can't be made to fit by moving the strand, the M5's map can be changed to match the strand instead. This takes a computer with a USB cable and a serial monitor (115200 baud). For example, use the Arduino IDE's Serial Monitor, set to send a line ending.

- `hoop 10.5` / `hoop 9.5`: the same as the Top-button switch. `hoop` shows which map is in use.
- `tune`: steps through the 18 runs. Each one lights white, with its first LED green and last LED red; set where it starts and ends. Everything else shows dimly in its Layout color. The result is saved on the M5.
- `pixel 0`, then `+` / `-`: lights the same height on every diagonal, to check they line up. `skip R K`: hides K LEDs at the top of a diagonal run R, so its LEDs line up with the others.
- `show A-5`, `run 7`: light one part or one run.

The README's [Structure map](README.md#structure-map) section explains all of these. Switching the hoop size with the Top button replaces any tuning with that hoop's starting map.
