/// @file    jasper_lights.ino
/// @brief   Simple M5StickC Plus2 LED blinker for Jasper
/// @version 1.12.0
/// @date    2026-12-12
/// @author  John Cohn (patterns adapted from m5lights_v1 / Larry's patterns)
///
/// Auto mode: a new pattern every minute, in a fixed order. Manual: stays on one.
/// A button (big front button): next pattern (patterns cross-fade; auto mode stays on,
///   its minute starting over); hold 1 s to turn off (deep sleep), press again to turn on
/// Top side button (B): cycle through 6 brightness levels
/// Bottom side button (power button): cycle through 6 speed levels; hold 1 s for the
///   next mode: auto -> night (dim red/amber patterns) -> manual
/// Turns itself off after 15 minutes without button presses
/// WiFi remote control (wifi_remote.ino) is built only when secrets.h exists. It's
///   turned off (secrets.h.off) because WiFi made the LEDs glitch.
///
/// @changelog
/// v1.12.0 - Layout test pattern (each string and ring arc in its own color, the
///           first LED of each run white) for routing a new build, replacing Segment
///           Map; switching to manual starts on it. Test patterns are manual-only and
///           never in the auto rotation. Night mode (auto -> night -> manual):
///           five dim deep red / amber patterns (8-20% duty, no blue), a new one
///           every 5 minutes. The mode is saved and survives restarts and off/on. Serial
///           'hoop 10.5' (or holding Top 3 s on Layout) loads a starting map for a
///           10.5" hoop (see BUILDIT.md). Build option -DGIZZO: Gizzo's five-diagonal
///           light with its own strand path (see BUILDIT_GIZZO.md)
/// v1.11.0 - A press skips to the next pattern without leaving auto mode; holding the
///           bottom button is the only auto/manual switch; a single 1 s hold of A
///           turns off; auto-off after 15 minutes (was an hour); B&W mode removed;
///           LED strip sent once per frame; serial takes the button controls. WiFi
///           setup hotspot and remote control over MQTT (Google Home) added but
///           turned off: WiFi made the LEDs glitch
/// v1.10.0 - B&W mode (hold power button), auto-off after an hour idle, whites stay
///           white at low brightness (channels round together, correction fades in)
/// v1.9.2 - Spatial dithering with fixed per-LED thresholds: smooth large fades,
///          no temporal dithering (no flicker)
/// v1.9.1 - No dithering on dim LEDs (it flickered); half-step dithering at 66 Hz
///          only on bright ones; hysteresis on rounding
/// v1.9.0 - Smooth fades: 16-bit gamma and brightness with temporal dithering at
///          ~150 Hz; fixed pattern order (numbered on screen); slower White Comet
/// v1.8.3 - Always start in auto mode, at power-up too
/// v1.8.2 - Shorter A holds: 1.5 s for auto mode, 3.5 s for off
/// v1.8.1 - Turning back on with A always starts in auto mode
/// v1.8.0 - Brightness, speed, pattern and mode saved and restored at power-up;
///          hold A 2 s = auto mode, 5 s = off (deep sleep), press A to turn on
/// v1.7.0 - Auto mode (new pattern every minute, long press A to return to it),
///          shuffled pattern order, test patterns behind INCLUDE_TEST_PATTERNS, and
///          B&W structure patterns: Cone Stripes, Pinwheel, B&W Spiral, Strings & Ring
/// v1.6.0 - Power button cycles 6 speed levels (0.4x-10x, level 2 = original speed)
/// v1.5.0 - Per-string top skip (hidden LEDs at A) so heights line up; serial 'skip R K'
/// v1.4.0 - Smoother White Comet, Falling Rings and Map Check (sub-LED positions,
///          soft leading edge); slower twinkles; serial 'pixel N' alignment check
/// v1.3.1 - Fixed strand path after the jumper (6 -> 5 -> A -> 6, not 6 -> A -> 5 -> 6);
///          Map Check pattern and serial show/run segment viewer
/// v1.3.0 - Rising Rainbow, Rainbow Spiral, Slow Orbit and Ripples patterns;
///          slower, softer Falling Rings
/// v1.2.1 - Tuned LED map built into the code
/// v1.2.0 - Structure map of the hanging ring (strings A-1..A-6, arcs 1-2..6-1),
///          serial tuner for the map, Segment Map and Falling Rings patterns
/// v1.1.1 - Starry Night and Pastel Twinkle keep separate twinkle state
/// v1.1.0 - Added baby-friendly patterns (B&W Stripes, Starry Night, White Comet,
///          Breathe, Pastel Twinkle), B button brightness, removed Wavy Flag
/// v1.0.0 - Initial version stripped down from m5lights_v1

#include <M5StickCPlus2.h>
#include <FastLED.h>

// With WiFi on, the LED driver needs its biggest buffer or WiFi interrupts cause
// green flashes and stutters. FastLED builds its driver separately, so this has to
// be a compiler flag: build with ./upload.sh, not the Arduino IDE's Upload button.
#if !defined(FASTLED_RMT_STATIC_ALLOCATION) || FASTLED_RMT_STATIC_ALLOCATION != 1
#warning "Built without the LED driver flags: expect glitches with WiFi on. Use ./upload.sh"
#endif
#include <Preferences.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include <driver/rtc_io.h>

#define VERSION "1.12.0"

// Which light this is built for. Jasper's (the default) has six diagonals and the
// original strand path. Gizzo's has five diagonals and a neater path: A-1 down, once
// round the ring, back up A-1, then down and back up each other diagonal (see
// BUILDIT_GIZZO.md). Build Gizzo's with "./upload.sh --gizzo" or
// "./make_update.sh gizzo", which add -DGIZZO.
#ifdef GIZZO
#define LIGHT_NAME "Gizzo Lights"
#define BUILD_GUIDE "BUILDIT_GIZZO.md"
#define NUM_POINTS 5
#define RUN_RANGE "1-15"  // Runs in the strand path, for the help text
#else
#define LIGHT_NAME "Jasper Lights"
#define BUILD_GUIDE "BUILDIT.md"
#define NUM_POINTS 6
#define RUN_RANGE "1-18"
#endif

// Remote control is built in only when secrets.h (MQTT broker login) exists
#if __has_include("secrets.h")
#include "secrets.h"
#define REMOTE_ENABLED 1
#else
#define REMOTE_ENABLED 0
#endif

enum NetStatus { NET_DISABLED, NET_SETUP, NET_CONNECTING, NET_NO_SERVER, NET_ONLINE };
extern volatile NetStatus netStatus;
bool lightsOn = true;  // False while off but still listening for remote commands

// Hardware config
#define LED_PIN 32
#define NUM_LEDS 200
#define COLOR_ORDER GRB
#define CHIPSET WS2811

#define FADE_DURATION_MS 1500        // Cross-fade time between patterns
#define NIGHT_FADE_DURATION_MS 8000  // ... when either one is a night pattern: very gentle
#define FRAME_MS 16            // ~60 FPS

// Brightness levels cycled by the top button (B). 25 was the m5lights_v1 default,
// chosen for M5Stick 5V power stability -- the top levels draw a lot more
// current, especially on the all-white patterns.
const uint8_t brightnessLevels[] = { 4, 8, 15, 25, 40, 60 };
#define NUM_BRIGHTNESS_LEVELS (sizeof(brightnessLevels) / sizeof(brightnessLevels[0]))

// Night patterns use these instead. The brightest LEDs are lit (PWM duty) about
// 1.5, 2.5, 4, 7, 12 or 20% of the time: very dim at the bottom, up to the 20% asked
// for an infant's room at night. Full pattern value tops out at 225/255 (see
// initOutput()), so duty = level * 225 / 255^2.
const uint8_t nightBrightnessLevels[] = { 4, 7, 12, 20, 34, 58 };
static_assert(sizeof(nightBrightnessLevels) == sizeof(brightnessLevels), "One night level per brightness level");
uint8_t brightnessIndex = 3;  // Start at 25

// Speed levels cycled by the bottom (power) button, in 1/16ths: 0.4x, 1x, 2x, 3.5x, 6x, 10x.
// Level 2 (1x) is the speed the patterns were designed at.
const uint8_t speedLevels[] = { 6, 16, 32, 56, 96, 160 };
#define NUM_SPEED_LEVELS (sizeof(speedLevels) / sizeof(speedLevels[0]))

// Night patterns use these instead, so even the fastest stays gentle: 0.25x, 0.5x,
// 1x, 1.5x, 2.25x, 3.5x of the speed they were designed at.
const uint8_t nightSpeedLevels[] = { 4, 8, 16, 24, 36, 56 };
static_assert(sizeof(nightSpeedLevels) == sizeof(speedLevels), "One night speed per speed level");

extern uint8_t currentPattern, speedIndex;
bool isNightPattern(int p);

// Current speed in 1/16ths
int speed16() {
  return isNightPattern(currentPattern) ? nightSpeedLevels[speedIndex] : speedLevels[speedIndex];
}
uint8_t speedIndex = 1;

// Scales a per-frame step by the speed setting. 'carry' keeps the leftover fraction
// between frames (one per animated variable), so slow speeds still move smoothly.
int speedStep(int step, int &carry) {
  long x = (long)step * speed16() + carry;  // In 1/16ths
  long whole = (x >= 0) ? x / 16 : -((-x + 15) / 16);     // Round down, also for negatives
  carry = x - whole * 16;
  return whole;
}

// (v + d) wrapped into 0..m-1
int wrapAdd(int v, int d, int m) {
  return ((v + d) % m + m) % m;
}

CRGB leds[NUM_LEDS];
Preferences prefs;  // Flash storage for the LED map and saved settings

// ===== OUTPUT: GAMMA, BRIGHTNESS AND DITHERING =====
// Patterns write 0-255 values into leds[] on a perceptual scale. showLeds() turns
// them into light: a smooth gamma curve, color correction and the brightness level
// are applied at 16-bit precision, then each value is rounded to one of the LED's
// 256 steps (at low brightness only a couple of dozen of them are in use).
//
// Rounding uses spatial dithering: every LED has its own fixed threshold, spread
// evenly across the strand. At a value of 3.4 steps, the 40% of LEDs with the lowest
// thresholds show 4 and the rest show 3. During a fade, LEDs step up one at a time
// instead of all at once, so large areas brighten smoothly, but each LED only
// changes once per step (nothing flickers). Hysteresis stops an LED chattering if
// its value hovers right at its threshold.
//
// Only the brightest channel of each LED is rounded that way; the other two are set
// in proportion to it, so all three step together. Rounding them separately made
// fading whites flash red or blue at their edges.
//
// Color correction (the LEDs' green and blue are stronger than red) can't be shown
// with the few steps used at low brightness: green at 69% of 2 steps rounds to 1,
// which looks lavender. So it fades in from none at the bottom step to full at
// FULL_CORRECTION_LEVEL.
#define HYSTERESIS 24              // In 1/256ths of a step
#define FULL_CORRECTION_LEVEL 8    // Output step at which color correction is complete

CRGB outLeds[NUM_LEDS];                // What is actually sent to the strip
uint16_t gamma16[256];                 // Pattern value -> light, 0..65535
uint8_t threshold[NUM_LEDS];           // Per-LED rounding threshold, 1..255
uint8_t ledLevel[NUM_LEDS];            // Current step of each LED's brightest channel
const uint8_t colorCorrection[3] = { 255, 176, 240 };  // FastLED's TypicalLEDStrip

void initOutput() {
  // Values up to 14 are black (dark gaps in the waves); above that a 2.15 power
  // curve, topping out at 225/255 like the original 8-bit gamma table
  for (int x = 0; x < 256; x++) {
    float f = (x <= 14) ? 0.0f : powf((x - 14) / 241.0f, 2.15f);
    gamma16[x] = (uint16_t)(f * (225.0f / 255.0f) * 65535.0f + 0.5f);
  }
  // Evenly spaced thresholds in a random order along the strand. Never 0, or
  // black would round up.
  for (int i = 0; i < NUM_LEDS; i++) threshold[i] = 1 + i * 254 / (NUM_LEDS - 1);
  for (int i = NUM_LEDS - 1; i > 0; i--) {
    int j = random(i + 1);
    uint8_t t = threshold[i]; threshold[i] = threshold[j]; threshold[j] = t;
  }
}

uint32_t showCount = 0;  // Strip refreshes, for the "fps" serial command
uint32_t fpsStartCount = 0;
unsigned long fpsStartTime = 0;  // 0 = not measuring

// Brightness actually used, in 1/256ths. It eases toward the setting over about a
// second, so changing brightness, or between day and night levels, is never a jump.
uint32_t brightSmooth = 0;

void showLeds() {
  showCount++;
  if (fpsStartTime && millis() - fpsStartTime >= 1000) {
    Serial.printf("Strip refreshes per second: %lu\n", (unsigned long)(showCount - fpsStartCount));
    fpsStartTime = 0;
  }
  bool night = isNightPattern(currentPattern);
  uint32_t target = (night ? nightBrightnessLevels[brightnessIndex] : brightnessLevels[brightnessIndex]) * 256;
  if (brightSmooth == 0) brightSmooth = target;  // First frame
  brightSmooth += ((int32_t)target - (int32_t)brightSmooth) / 24;
  if (abs((int32_t)target - (int32_t)brightSmooth) < 24) brightSmooth = target;

  for (int i = 0; i < NUM_LEDS; i++) {
    // Light per channel, in 1/256ths of an output step, before color correction
    int32_t v[3];
    for (int c = 0; c < 3; c++) v[c] = (uint64_t)gamma16[leds[i][c]] * brightSmooth / (255 * 256);
    int32_t m = max(v[0], max(v[1], v[2]));

    // Round the brightest channel at this LED's threshold, with hysteresis
    int th = threshold[i];
    int level = (m - th + 256) >> 8;
    int prev = ledLevel[i];
    if (level == prev + 1 && m < prev * 256 + th + HYSTERESIS) level = prev;
    else if (level == prev - 1 && m > (prev - 1) * 256 + th - HYSTERESIS) level = prev;
    if (m == 0) level = 0;  // Black is black (and m is divided by below)
    ledLevel[i] = level;

    if (level == 0) {
      outLeds[i] = CRGB::Black;
      continue;
    }
    // Color correction, fading in from none at step 1 to full at FULL_CORRECTION_LEVEL
    // Night patterns get full correction at every level: their colors have no blue, so
    // the lavender problem doesn't arise, and without it dim ambers turn yellow
    int blend = night ? FULL_CORRECTION_LEVEL - 1 : min(level - 1, FULL_CORRECTION_LEVEL - 1);
    for (int c = 0; c < 3; c++) {
      int corr = 255 - (255 - colorCorrection[c]) * blend / (FULL_CORRECTION_LEVEL - 1);
      // This channel's share of the brightest one, times the rounded level. Night
      // colors round down: green is far brighter to the eye than red, so at the
      // first step or two, green rounded up to match red looks green, not orange.
      outLeds[i][c] = (v[c] * level * corr / 255 + (night ? 0 : m / 2)) / m;
    }
  }
  FastLED.show();
}

// Patterns call this to set a color; gamma is applied later, in showLeds()
CRGB gammaRGB(byte r, byte g, byte b) {
  return CRGB(r, g, b);
}

// ===== FIXED-POINT MATH =====
// Sine lookup table (0-180). MUST be signed char: ESP32 'char' is unsigned,
// which breaks the sine wave troughs (no dark gaps).
const signed char sineTable[181] = {
  0,1,2,3,5,6,7,8,9,10,11,12,13,15,16,17,
  18,19,20,21,22,23,24,25,27,28,29,30,31,32,33,34,
  35,36,37,38,39,40,42,43,44,45,46,47,48,49,50,51,
  52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,
  67,68,69,70,71,72,73,74,75,76,77,77,78,79,80,81,
  82,83,83,84,85,86,87,88,88,89,90,91,92,92,93,94,
  95,95,96,97,97,98,99,100,100,101,102,102,103,104,104,105,
  105,106,107,107,108,108,109,110,110,111,111,112,112,113,113,114,
  114,115,115,116,116,117,117,117,118,118,119,119,120,120,120,121,
  121,121,122,122,122,123,123,123,123,124,124,124,124,125,125,125,
  125,125,126,126,126,126,126,126,126,127,127,127,127,127,127,127,
  127,127,127,127,127
};

// Angle in 720 units per cycle; returns -127..+127
signed char fixSin(int angle) {
  angle %= 720;
  if (angle < 0) angle += 720;
  return (angle <= 360) ?
     sineTable[(angle <= 180) ? angle : (360 - angle)] :
    -sineTable[(angle <= 540) ? (angle - 360) : (720 - angle)];
}

signed char fixCos(int angle) {
  angle %= 720;
  if (angle < 0) angle += 720;
  return (angle <= 360) ?
    ((angle <= 180) ?  sineTable[180 - angle]  :
                      -sineTable[angle - 180]) :
    ((angle <= 540) ? -sineTable[540 - angle]  :
                       sineTable[angle - 540]);
}

// HSV to RGB with 1536 hue units (smoother than FastLED's 256)
void hsvToRgb(int h, byte s, byte v, byte *r, byte *g, byte *b) {
  h %= 1536;
  if (h < 0) h += 1536;

  byte sextant = h >> 8;
  byte frac = h & 255;
  byte vs = (v * s) >> 8;
  byte p = v - vs;
  byte q = v - ((vs * frac) >> 8);
  byte t = v - ((vs * (255 - frac)) >> 8);

  switch (sextant) {
    case 0: *r = v; *g = t; *b = p; break;
    case 1: *r = q; *g = v; *b = p; break;
    case 2: *r = p; *g = v; *b = t; break;
    case 3: *r = p; *g = q; *b = v; break;
    case 4: *r = t; *g = p; *b = v; break;
    default: *r = v; *g = p; *b = q; break;
  }
}

// ===== STRUCTURE MAP =====
// The strand is hung on a hanging cone: a small ring 'A' at the top, six strings
// A-1..A-6 going down to six equally spaced points 1..6 on a wooden ring
// (~9.5" across, strings ~7"). The single strand snakes through it, covering some
// segments two or three times. Each "run" below is one pass of the strand along one
// segment, in strand order. LEDs 0-99 and 100-199 are joined by a jumper at A.
//
// These values were tuned on the real structure with the serial tuner (2026-09-26).
// To re-tune, type "tune" in the serial monitor. Tuned values are saved in
// flash and override these; "reset" goes back to these.

#define NODE_A 0  // Points on the ring are 1..6

struct Run {
  uint8_t from, to;    // Node the strand starts this run at, and ends at
  int16_t start, end;  // First and last LED index (inclusive)
  int16_t skip;        // Strings only: LEDs at the top hidden in dead space (dark).
                       // Negative leaves a gap at the top instead. The bottom LED
                       // stays at the bottom either way. Set with "skip" over serial.
};

#ifdef GIZZO
// Gizzo's light, on the same 9.5" ring with ~7" diagonals: 14 LEDs per diagonal
// pass, 54 around the ring. A starting map: not yet tuned on a real build.
const Run defaultRuns[] = {
  // from, to, start, end, skip
  {NODE_A, 1,   0,  13},
  {1, 2,       14,  24},
  {2, 3,       25,  35},
  {3, 4,       36,  46},
  {4, 5,       47,  57},
  {5, 1,       58,  67},
  {1, NODE_A,  68,  81},
  {NODE_A, 2,  82,  95},
  {2, NODE_A,  96, 109},  // The two 100-LED strings join between LEDs 99 and 100
  {NODE_A, 3, 110, 123},
  {3, NODE_A, 124, 137},
  {NODE_A, 4, 138, 151},
  {4, NODE_A, 152, 165},
  {NODE_A, 5, 166, 179},
  {5, NODE_A, 180, 193},
  // LEDs 194-199 are past the end, at A
};

// The same path on a 10.5" hoop with 6.5" diagonals: 13 LEDs per diagonal pass,
// 12 per ring arc
const Run hoop105Runs[] = {
  {NODE_A, 1,   0,  12},
  {1, 2,       13,  24},
  {2, 3,       25,  36},
  {3, 4,       37,  48},
  {4, 5,       49,  60},
  {5, 1,       61,  72},
  {1, NODE_A,  73,  85},
  {NODE_A, 2,  86,  98},
  {2, NODE_A,  99, 111},  // The two 100-LED strings join between LEDs 99 and 100
  {NODE_A, 3, 112, 124},
  {3, NODE_A, 125, 137},
  {NODE_A, 4, 138, 150},
  {4, NODE_A, 151, 163},
  {NODE_A, 5, 164, 176},
  {5, NODE_A, 177, 189},
  // LEDs 190-199 are past the end, at A
};
#else
const Run defaultRuns[] = {
  // from, to, start, end, skip
  {NODE_A, 5,   0,  13},
  {5, 4,       14,  22},
  {4, 3,       23,  29},
  {3, NODE_A,  30,  43, -2},
  {NODE_A, 4,  44,  57},
  {4, 3,       58,  65},
  {3, 2,       66,  74},
  {2, 1,       75,  84},
  {1, NODE_A,  85,  99},
  // Jumper at A
  {NODE_A, 2, 100, 115},
  {2, 1,      116, 125},
  {1, 6,      126, 133},
  {6, 5,      134, 142},
  {5, NODE_A, 143, 156},
  {NODE_A, 6, 157, 167, -3},
  {6, 1,      168, 177},
  {1, 2,      178, 189},
  {2, 3,      190, 196},
  // LEDs 197-199 are past the end of the structure
};

// Starting map for a copy built on a 10.5" hoop with 6.5" strings (see BUILDIT.md):
// the same strand path, 13 LEDs per string and 10 per ring arc. Load it with the
// serial command "hoop 10.5", then fine-tune with "tune" like any map.
const Run hoop105Runs[] = {
  {NODE_A, 5,   0,  12},
  {5, 4,       13,  22},
  {4, 3,       23,  32},
  {3, NODE_A,  33,  44, -1},
  {NODE_A, 4,  45,  57},
  {4, 3,       58,  67},
  {3, 2,       68,  77},
  {2, 1,       78,  87},
  {1, NODE_A,  88,  99, -1},
  // Jumper at A
  {NODE_A, 2, 100, 112},
  {2, 1,      113, 122},
  {1, 6,      123, 132},
  {6, 5,      133, 142},
  {5, NODE_A, 143, 155},
  {NODE_A, 6, 156, 168},
  {6, 1,      169, 178},
  {1, 2,      179, 188},
  {2, 3,      189, 198},
  // LED 199 is past the end of the structure
};

#endif

#define NUM_RUNS (sizeof(defaultRuns) / sizeof(defaultRuns[0]))
static_assert(sizeof(hoop105Runs) == sizeof(defaultRuns), "hoop105Runs needs the same runs as defaultRuns");
Run runs[NUM_RUNS];
const char* nodeNames[] = { "A", "1", "2", "3", "4", "5", "6" };

// Serial tuner state (see SERIAL TUNER below)
bool tuning = false;
int tuneRun = 0;

// Serial "show" state (see SEGMENT VIEWER below): -1 = not showing
int showSeg = -1;  // Show every run covering this segment
int showRun = -1;  // Or show just this run
int showPixel = -1;  // Or show this pixel (0 = top) on every string
#define SHOWING (showSeg >= 0 || showRun >= 0 || showPixel >= 0)

// Segments, independent of how many times the strand covers them:
//   0-5  = strings A-1..A-6
//   6-11 = ring arcs 1-2, 2-3, 3-4, 4-5, 5-6, 6-1
//   (Gizzo's: 0-4 = A-1..A-5, 5-9 = 1-2, 2-3, 3-4, 4-5, 5-1)
#define NUM_SEGMENTS (2 * NUM_POINTS)
#define SEG_NONE 255
#define IS_STRING(seg) ((seg) < NUM_POINTS)

// Per-LED map, rebuilt by buildMap() whenever runs[] changes.
uint8_t ledSeg[NUM_LEDS];    // Segment, or SEG_NONE if no run covers this LED
uint8_t ledPos[NUM_LEDS];    // 0-255 along the segment: strings from A down,
                             // arcs from the lower point (6-1 from 6 to 1)
uint8_t ledDown[NUM_LEDS];   // 0 at A .. 255 at the wooden ring
uint8_t ledAngle[NUM_LEDS];  // 0-255 around the ring, point 1 = 0, increasing toward 2

// Segment for a run between two nodes; 'flip' is true when the strand runs against
// the segment's direction.
uint8_t segmentFor(uint8_t from, uint8_t to, bool &flip) {
  flip = false;
  if (from == NODE_A) return to - 1;
  if (to == NODE_A) { flip = true; return from - 1; }
  if (to == from % NUM_POINTS + 1) return NUM_POINTS + from - 1;
  flip = true;
  return NUM_POINTS + to - 1;
}

void buildMap() {
  memset(ledSeg, SEG_NONE, sizeof(ledSeg));
  memset(ledPos, 0, sizeof(ledPos));
  memset(ledDown, 0, sizeof(ledDown));
  memset(ledAngle, 0, sizeof(ledAngle));

  for (int r = 0; r < NUM_RUNS; r++) {
    bool flip;
    uint8_t seg = segmentFor(runs[r].from, runs[r].to, flip);
    int n = runs[r].end - runs[r].start + 1;
    int skip = IS_STRING(seg) ? runs[r].skip : 0;
    int slots = n - skip;  // Evenly spaced positions from the segment's start to its end
    if (slots < 1) continue;
    for (int i = 0; i < n; i++) {
      int led = runs[r].start + i;
      if (led < 0 || led >= NUM_LEDS) continue;
      int p = flip ? n - 1 - i : i;  // Index from the segment's start (top of a string)
      int q = p - skip;
      if (q < 0) continue;           // Hidden at the top: left unmapped (dark)
      uint8_t pos = (2 * q + 1) * 256 / (2 * slots);  // Center of each LED's share
      ledSeg[led] = seg;
      ledPos[led] = pos;
      if (IS_STRING(seg)) {
        ledDown[led] = pos;
        ledAngle[led] = seg * 256 / NUM_POINTS;
      } else {
        ledDown[led] = 255;
        ledAngle[led] = (seg - NUM_POINTS) * 256 / NUM_POINTS + pos / NUM_POINTS;
      }
    }
  }
}

// ===== PATTERNS =====
// Each pattern draws one frame into leds[]. 'reset' is true on the first frame
// after the pattern is selected, so it can pick fresh random parameters.

// Pattern: Solid color slowly fading through the rainbow
void solidColor(bool reset) {
  static int hue = 0;
  static int carry = 0;
  if (reset) hue = random(1536);

  byte r, g, b;
  hsvToRgb(hue, 255, 255, &r, &g, &b);
  fill_solid(leds, NUM_LEDS, gammaRGB(r, g, b));

  hue = wrapAdd(hue, speedStep(2, carry), 1536);
}

// Pattern: Rotating rainbow across the strand
void rainbow(bool reset) {
  static int colorOffset = 0;
  static int totalHueSpan = 1536;
  static int increment = 4;
  static int carry = 0;

  if (reset) {
    colorOffset = 0;
    totalHueSpan = (1 + random(4 * ((NUM_LEDS + 31) / 32))) * 1536;
    increment = 4 + random(5);
    if (random(2) == 0) totalHueSpan = -totalHueSpan;
    if (random(2) == 0) increment = -increment;
  }

  for (int i = 0; i < NUM_LEDS; i++) {
    byte r, g, b;
    hsvToRgb(colorOffset + totalHueSpan * i / NUM_LEDS, 255, 255, &r, &g, &b);
    leds[i] = gammaRGB(r, g, b);
  }

  colorOffset = wrapAdd(colorOffset, speedStep(increment, carry), 1536);
}

// Pattern: Single-color sine waves with dark gaps, chasing along the strand
void sineWaveChase(bool reset) {
  static int baseHue = 0;
  static int waveSpan = 720;
  static int increment = 4;
  static int waveOffset = 0;
  static int carry = 0;

  if (reset) {
    baseHue = random(1536);
    waveSpan = (1 + random(4 * ((NUM_LEDS + 31) / 32))) * 720;
    increment = 3 + random(4);
    if (random(2) == 0) increment = -increment;
    waveOffset = 0;
  }

  for (int i = 0; i < NUM_LEDS; i++) {
    signed char sineValue = fixSin(waveOffset + waveSpan * i / NUM_LEDS);
    byte r, g, b;
    if (sineValue >= 0) {
      // Positive half: fade toward white
      hsvToRgb(baseHue, 254 - sineValue * 2, 255, &r, &g, &b);
    } else {
      // Negative half: fade toward black (the dark gaps)
      hsvToRgb(baseHue, 255, 254 + sineValue * 2, &r, &g, &b);
    }
    leds[i] = gammaRGB(r, g, b);
  }

  waveOffset = wrapAdd(waveOffset, speedStep(increment, carry), 720);
}

// ----- Baby-friendly patterns -----
// Newborns see high-contrast black & white best, so several of these use only
// white on black. All of them move slowly.

// Pattern: Wide black & white stripes drifting slowly along the strand
void bwStripes(bool reset) {
  static int stripeSpan = 720 * 5;  // 720 = one white + one black stripe
  static int increment = 2;
  static int offset = 0;
  static int carry = 0;

  if (reset) {
    stripeSpan = 720 * (3 + random(6));  // 3-8 white stripes along the strand
    increment = 1 + random(2);
    if (random(2) == 0) increment = -increment;
    offset = 0;
  }

  for (int i = 0; i < NUM_LEDS; i++) {
    // Steepen the sine wave into stripes with soft edges
    int v = constrain(128 + fixSin(offset + stripeSpan * i / NUM_LEDS) * 4, 0, 255);
    leds[i] = gammaRGB(v, v, v);
  }

  offset = wrapAdd(offset, speedStep(increment, carry), 720);
}

// ----- Night colors -----
// Night patterns only use deep red through orange to a deep yellow, with no blue
// (asked for an infant's room at night: around RGB 60, 15, 0). 'warmth' 0 is pure
// red; about 105 is amber, with green at 1/4 of red at the LEDs like 60, 15, 0;
// 255 is a deep yellow-orange, green at 60% of red. Gamma and green's color
// correction (69%) are undone so these ratios hold at any brightness.
//
// At the dimmest levels each LED has only a few steps, so green can only be 0, 1 or
// 2 steps: colors come out as a few distinct shades (red, orange, yellow), and an
// LED fading in or out may change shade as it passes through the lowest steps.
#define AMBER_GREEN_PER_1000 870  // 0.6 at the LEDs / 0.69 color correction

// Smallest pattern value whose light is at least 'light' (inverse of gamma16[])
byte inverseGamma(uint32_t light) {
  int lo = 0, hi = 255;
  while (lo < hi) {
    int mid = (lo + hi) / 2;
    if (gamma16[mid] >= light) hi = mid; else lo = mid + 1;
  }
  return lo;
}

CRGB emberColor(byte warmth, byte v) {
  // In 64 bits: gamma16 (up to ~58000) x warmth x 870 overflows 32 bits, which wrapped
  // green to near zero and snapped the brightest, most yellow pixels back to red
  uint32_t light = (uint64_t)gamma16[v] * warmth * AMBER_GREEN_PER_1000 / (255UL * 1000);
  return CRGB(v, light ? inverseGamma(light) : 0, 0);
}

// Used by Starry Night, Pastel Twinkle and Ember Twinkle: lights fade in and out at random spots.
// Each pattern owns its own TwinkleState so they don't disturb each other when
// both are drawn during a cross-fade.
// phase 0 = off; 1..255 = rising then falling.
struct TwinkleState {
  uint8_t phase[NUM_LEDS];
  uint16_t hue[NUM_LEDS];
  int carry;
};

// Explicit prototype so the Arduino builder doesn't auto-generate one above the struct
enum TwinkleStyle { TWINKLE_WHITE, TWINKLE_PASTEL, TWINKLE_EMBER };
void twinkle(TwinkleState &state, bool reset, TwinkleStyle style);

void twinkle(TwinkleState &state, bool reset, TwinkleStyle style) {
  uint8_t *phase = state.phase;
  uint16_t *hue = state.hue;

  if (reset) memset(phase, 0, sizeof(state.phase));
  int step = speedStep(1, state.carry);  // ~4 seconds per twinkle at 1x

  for (int i = 0; i < NUM_LEDS; i++) {
    if (phase[i] == 0) {
      // Chance per frame of a new twinkle starting here (2 in 1000 at 1x)
      if (random(16000) < 2 * speed16()) {
        phase[i] = 1;
        hue[i] = random(1536);
      }
    } else if (phase[i] + step > 255) {
      phase[i] = 0;
    } else {
      phase[i] += step;
    }

    byte v = (phase[i] < 128) ? phase[i] * 2 : (255 - phase[i]) * 2;
    byte r, g, b;
    if (style == TWINKLE_EMBER) {
      leds[i] = emberColor(hue[i] % 256, v);
      continue;
    }
    if (style == TWINKLE_PASTEL) {
      hsvToRgb(hue[i], 150, v, &r, &g, &b);
    } else {
      r = g = b = v;
    }
    leds[i] = gammaRGB(r, g, b);
  }
}

// Pattern: White stars twinkling on black
void starryNight(bool reset) {
  static TwinkleState state;
  twinkle(state, reset, TWINKLE_WHITE);
}

// Pattern: One to three white comets with fading tails gliding on black
void whiteComet(bool reset) {
  static int numComets = 1;
  static int tailLength = 20;
  static int speed = 8;      // In 1/16ths of an LED per frame
  static long position = 0;  // In 1/16ths of an LED
  static int carry = 0;

  if (reset) {
    numComets = 1 + random(3);
    tailLength = 15 + random(20);
    speed = 1 + random(2);  // ~4-8 LEDs per second at 1x
    if (random(2) == 0) speed = -speed;
    position = 0;
  }

  // Everything in 1/16ths of an LED, so the comet moves smoothly between LEDs
  long spacing16 = (long)(NUM_LEDS / numComets) * 16;
  long tail16 = (long)tailLength * 16;
  for (int i = 0; i < NUM_LEDS; i++) {
    // Distance behind the nearest comet head (in the direction of travel)
    long d = (speed > 0) ? position - i * 16L : i * 16L - position;
    d %= spacing16;
    if (d < 0) d += spacing16;
    if (d > spacing16 - 16) d -= spacing16;  // Within one LED ahead of a head

    long t = 0;
    if (d < 0) t = 255 * (16 + d) / 16;                      // Fading in just ahead
    else if (d < tail16) t = 255 * (tail16 - d) / tail16;    // Tail
    byte v = t * t / 255;  // Squared falloff for a smooth tail
    leds[i] = gammaRGB(v, v, v);
  }

  position += speedStep(speed, carry);
  if (position < 0) position += (long)NUM_LEDS * 16;
  if (position >= (long)NUM_LEDS * 16) position -= (long)NUM_LEDS * 16;
}

// Pattern: Whole strand slowly breathing a soft pastel color that drifts
void breathe(bool reset) {
  static int hue = 0;
  static int phase = 0;
  static int carryPhase = 0, carryHue = 0;

  if (reset) {
    hue = random(1536);
    phase = 540;  // Start at the dim point of the breath
  }

  // ~4 seconds per breath, never fully dark
  byte v = 90 + (fixSin(phase) + 127) * 165 / 254;
  byte r, g, b;
  hsvToRgb(hue, 160, v, &r, &g, &b);
  fill_solid(leds, NUM_LEDS, gammaRGB(r, g, b));

  phase = wrapAdd(phase, speedStep(3, carryPhase), 720);
  hue = wrapAdd(hue, speedStep(1, carryHue), 1536);
}

// Pattern: Soft pastel lights twinkling on black
void pastelTwinkle(bool reset) {
  static TwinkleState state;
  twinkle(state, reset, TWINKLE_PASTEL);
}

// ----- Structure patterns -----
// These use the structure map above.

// Fixed color for each segment, used by the Layout pattern and the tuner. Strings
// A-1..A-6 get the six strongest colors (they all meet at A). Each ring arc gets the
// in-between hue on the far side of the color wheel from its two strings, so it
// contrasts with both strings it touches: 1-2 azure, 2-3 violet, 3-4 pink,
// 4-5 orange, 5-6 lime, 6-1 spring green.
#ifdef GIZZO
// Gizzo's: strings red, yellow, green, blue, magenta. The strand goes round the ring
// once, in one piece, so the whole ring is one color (cyan, unlike any string); the
// white first LED of each arc's run marks the points.
const char* segmentNames[NUM_SEGMENTS] = {
  "A-1", "A-2", "A-3", "A-4", "A-5", "1-2", "2-3", "3-4", "4-5", "5-1"
};
const char* segmentColorNames[NUM_SEGMENTS] = {
  "red", "yellow", "green", "blue", "magenta",
  "cyan", "cyan", "cyan", "cyan", "cyan"
};
const uint16_t segmentHues[NUM_SEGMENTS] = { 0, 256, 512, 1024, 1280, 768, 768, 768, 768, 768 };
#else
const char* segmentNames[NUM_SEGMENTS] = {
  "A-1", "A-2", "A-3", "A-4", "A-5", "A-6", "1-2", "2-3", "3-4", "4-5", "5-6", "6-1"
};
const char* segmentColorNames[NUM_SEGMENTS] = {
  "red", "yellow", "green", "cyan", "blue", "magenta",
  "azure", "violet", "pink", "orange", "lime", "spring green"
};
#endif

CRGB segmentColor(uint8_t seg, byte v) {
#ifdef GIZZO
  int hue = segmentHues[seg];
#else
  int hue = IS_STRING(seg) ? seg * 256 : ((seg - 6) * 256 + 128 + 768) % 1536;
#endif
  byte r, g, b;
  hsvToRgb(hue, 255, v, &r, &g, &b);
  return gammaRGB(r, g, b);
}

// Test pattern for routing the strand on a new build (see BUILDIT.md): each string
// and ring arc in its own solid color (segmentColor()), the same on every pass of the
// strand over it. The first LED of each run, in strand order, is white: it should
// sit just past the point the run starts at. Hidden (skipped) LEDs at A are lit too,
// since they're part of the run. LEDs in no run stay dark. Doesn't move.
void layoutTest(bool reset) {
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  for (int r = 0; r < NUM_RUNS; r++) {
    bool flip;
    CRGB c = segmentColor(segmentFor(runs[r].from, runs[r].to, flip), 255);
    for (int led = max((int)runs[r].start, 0); led <= runs[r].end && led < NUM_LEDS; led++) {
      leds[led] = (led == runs[r].start) ? CRGB(255, 255, 255) : c;
    }
  }
}

// Pattern: A ring of light slides down all six strings at once, lands on the
// wooden ring and fades out. Sometimes it rises from the ring up to A instead.
void fallingRings(bool reset) {
  static int pos = 0;      // Leading edge, in 1/16ths of ledDown units
  static int speed = 8;
  static int hue = 0;
  static bool rising = false;
  static int carry = 0;
  const int tail = 90;     // Length of the glow behind the leading edge
  const int lead = 24;     // Soft fade-in ahead of the leading edge (~1.3 LEDs)

  if (reset) {
    pos = -lead * 16;
    speed = 6 + random(6);  // ~7-11 s from A to the ring
    hue = random(1536);
    rising = random(3) == 0;
  }

  for (int i = 0; i < NUM_LEDS; i++) {
    if (ledSeg[i] == SEG_NONE) { leds[i] = CRGB::Black; continue; }
    int down = rising ? 255 - ledDown[i] : ledDown[i];
    long d = pos - down * 16L;  // How far the leading edge is past this LED, in 1/16ths
    long t = 0;
    if (d < 0 && d > -lead * 16) t = 255 * (lead * 16L + d) / (lead * 16);  // Fading in
    else if (d >= 0 && d < tail * 16L) t = 255 * (tail * 16L - d) / (tail * 16);
    byte v = t * t / 255;
    byte r, g, b;
    hsvToRgb(hue, 220, v, &r, &g, &b);
    leds[i] = gammaRGB(r, g, b);
  }

  pos += speedStep(speed, carry);
  if (pos / 16 > 255 + tail + 20) {  // Fully faded, plus a short dark pause
    pos = -lead * 16;
    hue = (hue + 256 + random(512)) % 1536;
  }
}

// Pattern: Rainbow from A down to the ring, drifting slowly up all strings together
void risingRainbow(bool reset) {
  static long offset = 0;   // In 1/16ths of a hue unit
  static int span = 768;    // Hue change from A to the ring
  static int carry = 0;

  if (reset) {
    offset = random(1536) * 16L;
    span = 512 + random(513);  // A third to two thirds of the rainbow
  }

  int base = offset / 16;
  for (int i = 0; i < NUM_LEDS; i++) {
    if (ledSeg[i] == SEG_NONE) { leds[i] = CRGB::Black; continue; }
    // Hue grows with distance down, and the base grows over time, so each
    // color moves up
    byte r, g, b;
    hsvToRgb(base + ledDown[i] * span / 256, 230, 255, &r, &g, &b);
    leds[i] = gammaRGB(r, g, b);
  }

  offset = wrapAdd(offset, speedStep(8, carry), 1536 * 16);  // ~50 s per rainbow cycle at 1x
}

// Pattern: Rainbow around the ring, twisting up the strings, slowly turning
void rainbowSpiral(bool reset) {
  static long offset = 0;   // In 1/16ths of a hue unit
  static int twist = 512;   // Extra hue change from A to the ring
  static int carry = 0;

  if (reset) {
    offset = random(1536) * 16L;
    twist = 256 + random(513);
    if (random(2) == 0) twist = -twist;
  }

  int base = offset / 16;
  for (int i = 0; i < NUM_LEDS; i++) {
    if (ledSeg[i] == SEG_NONE) { leds[i] = CRGB::Black; continue; }
    byte r, g, b;
    hsvToRgb(base + ledAngle[i] * 6 + ledDown[i] * twist / 256, 230, 255, &r, &g, &b);
    leds[i] = gammaRGB(r, g, b);
  }

  offset = wrapAdd(offset, speedStep(6, carry), 1536 * 16);  // ~70 s per turn at 1x
}

// Pattern: One or two soft pastel glows slowly circling the structure. Each
// string lights up as a glow passes it, with the ring glowing underneath.
void slowOrbit(bool reset) {
  static long angle = 0;   // In 1/16ths of a ledAngle unit
  static int speed = 3;
  static int glows = 1;
  static int hue = 0;
  static int carryAngle = 0, carryHue = 0;

  if (reset) {
    angle = random(256) * 16L;
    speed = random(2) ? 3 : -3;  // ~25 s per lap
    glows = 1 + random(2);
    hue = random(1536);
  }

  int period = 256 / glows;
  int width = period * 2 / 5;
  int a = angle / 16;
  for (int i = 0; i < NUM_LEDS; i++) {
    if (ledSeg[i] == SEG_NONE) { leds[i] = CRGB::Black; continue; }
    // Angular distance to the nearest glow
    int d = ((ledAngle[i] - a) % period + period) % period;
    d = min(d, period - d);
    byte v = 0;
    if (d < width) {
      int t = 255 * (width - d) / width;
      v = t * t / 255;
    }
    // With two glows, the second one is the complementary color
    int glowIndex = ((ledAngle[i] - a + period / 2) % 256 + 256) % 256 / period;
    byte r, g, b;
    hsvToRgb(hue + glowIndex * 768, 170, v, &r, &g, &b);
    leds[i] = gammaRGB(r, g, b);
  }

  angle = wrapAdd(angle, speedStep(speed, carryAngle), 256 * 16);
  hue = wrapAdd(hue, speedStep(1, carryHue), 1536);
}

// Pattern: Soft pastel waves drifting down the strings; the ring glows as each
// wave arrives
void ripples(bool reset) {
  static int phase = 0;
  static int hue = 0;
  static int carryPhase = 0, carryHue = 0;

  if (reset) {
    phase = random(720);
    hue = random(1536);
  }

  for (int i = 0; i < NUM_LEDS; i++) {
    if (ledSeg[i] == SEG_NONE) { leds[i] = CRGB::Black; continue; }
    // 1.5 waves along a string; squared for darker gaps between waves
    int s = fixSin(phase + ledDown[i] * 1080 / 256) + 127;  // 0..254
    byte v = s * s / 254;
    byte r, g, b;
    hsvToRgb(hue + ledDown[i] * 2, 170, v, &r, &g, &b);
    leds[i] = gammaRGB(r, g, b);
  }

  // Stepping backward makes the waves move down, ~12 s each at 1x
  phase = wrapAdd(phase, speedStep(-1, carryPhase), 720);
  hue = wrapAdd(hue, speedStep(1, carryHue), 1536);
}

// ----- Black & white structure patterns -----
// High contrast for a baby, all slow at speed level 2.

// Softened square wave: -127..127 sine in, steep but not hard-edged 0..255 out
byte softSquare(int sine, int steepness) {
  return constrain(128 + sine * steepness, 0, 255);
}

// Pattern: White bands drifting down (or up) all strings together; the ring
// glows as each band arrives
void coneStripes(bool reset) {
  static int offset = 0;
  static int increment = -1;
  static int bands = 1;  // Bands per string length
  static int carry = 0;

  if (reset) {
    offset = random(720);
    bands = 1 + random(2);
    increment = random(3) ? -1 : 1;  // Usually down (~12 s per band at 1x)
  }

  for (int i = 0; i < NUM_LEDS; i++) {
    if (ledSeg[i] == SEG_NONE) { leds[i] = CRGB::Black; continue; }
    byte v = softSquare(fixSin(offset + ledDown[i] * bands * 720 / 256), 3);
    leds[i] = gammaRGB(v, v, v);
  }

  offset = wrapAdd(offset, speedStep(increment, carry), 720);
}

// Shared by Pinwheel and B&W Spiral: white and black wedges around the structure,
// optionally twisting down the strings, slowly turning. Each pattern owns its own
// WedgeState so they don't disturb each other during a cross-fade.
struct WedgeState {
  int angle;    // In 1/16ths of a ledAngle unit
  int speed;
  int wedges;   // White wedges around the ring
  int twist;    // Phase change from A to the ring (720 = one full stripe)
  int carry;
};

// Explicit prototype so the Arduino builder doesn't auto-generate one above the struct
void wedges(WedgeState &state, bool reset, bool twisted);

void wedges(WedgeState &state, bool reset, bool twisted) {
  if (reset) {
    state.angle = random(256) * 16;
    state.speed = random(2) ? 2 : -2;  // ~6 s for white to move one string over at 1x
    // Pinwheel: every other string white (with five strings, two white wedges)
    state.wedges = twisted ? 1 + random(2) : NUM_POINTS / 2;
    state.twist = twisted ? (random(2) ? 720 : -720) : 0;
  }

  int a = state.angle / 16;
  for (int i = 0; i < NUM_LEDS; i++) {
    if (ledSeg[i] == SEG_NONE) { leds[i] = CRGB::Black; continue; }
    int phase = (ledAngle[i] - a) * state.wedges * 720 / 256 + ledDown[i] * state.twist / 256;
    byte v = softSquare(fixSin(phase), 3);
    leds[i] = gammaRGB(v, v, v);
  }

  state.angle = wrapAdd(state.angle, speedStep(state.speed, state.carry), 256 * 16);
}

// Pattern: Every other string white, the white slowly rotating around
void pinwheel(bool reset) {
  static WedgeState state;
  wedges(state, reset, false);
}

// Pattern: White and black stripes twisting down the strings like a barber pole,
// slowly turning
void bwSpiral(bool reset) {
  static WedgeState state;
  wedges(state, reset, true);
}

// Pattern: Strings and ring slowly trade places: strings white while the ring is
// dark, then the other way round
void stringsAndRing(bool reset) {
  static int phase = 0;
  static int carry = 0;
  if (reset) phase = 540;  // Start with the strings dim

  // ~12 s per full swap cycle at 1x
  int s = fixSin(phase);
  for (int i = 0; i < NUM_LEDS; i++) {
    if (ledSeg[i] == SEG_NONE) { leds[i] = CRGB::Black; continue; }
    byte v = softSquare(IS_STRING(ledSeg[i]) ? s : -s, 1);
    leds[i] = gammaRGB(v, v, v);
  }

  phase = wrapAdd(phase, speedStep(1, carry), 720);
}

// Test pattern: Diagnostic for the map. Repeats every 20 s:
//   0-6 s:  whole structure pure red, then green, then blue (2 s each). Every
//           LED should match; if some don't, those LEDs use a different color order.
//   6-20 s: a white dot on every string moving from A down to the ring; the ring
//           lights when they arrive. All dots, including both copies of A-5,
//           should move together.
void mapCheck(bool reset) {
  static unsigned long startTime = 0;
  if (reset) startTime = millis();
  unsigned long t = (millis() - startTime) % 20000;

  if (t < 6000) {
    CRGB c = (t < 2000) ? CRGB(255, 0, 0) : (t < 4000) ? CRGB(0, 255, 0) : CRGB(0, 0, 255);
    for (int i = 0; i < NUM_LEDS; i++) leds[i] = (ledSeg[i] == SEG_NONE) ? CRGB::Black : c;
    return;
  }

  // In 1/16ths of ledDown units: 0..279, past 255 so the ring stays lit a moment
  long dot = (long)(t - 6000) * 280 * 16 / 14000;
  const long width = 20 * 16;
  for (int i = 0; i < NUM_LEDS; i++) {
    long v = 0;
    if (ledSeg[i] != SEG_NONE) {
      if (IS_STRING(ledSeg[i])) {
        long dist = abs(ledDown[i] * 16L - dot);
        if (dist < width) v = 255 * (width - dist) / width;
      } else {
        v = constrain((dot - 230 * 16L) * 255 / (25 * 16), 0, 255);  // Fades in as dots arrive
      }
    }
    leds[i] = gammaRGB(v, v, v);
  }
}

// ----- Night patterns -----
// Deep red and amber only (emberColor()), dim (nightBrightnessLevels[]) and slow.
// Played by Night mode, every NIGHT_PATTERN_MS.

// Night pattern: Whole strand slowly breathing, drifting between red and amber
void emberBreathe(bool reset) {
  static long phase = 0, warmPhase = 0;  // In 1/16ths of fixSin() units
  static int carryPhase = 0, carryWarm = 0;
  if (reset) {
    phase = 540 * 16;  // Start at the dim point of the breath
    warmPhase = random(720) * 16L;
  }
  // ~6 seconds per breath at 1x, never fully dark; warmth drifts over ~6 minutes
  byte v = 80 + (fixSin(phase / 16) + 127) * 175 / 254;
  byte warmth = (fixSin(warmPhase / 16) + 127) * 255 / 254;
  fill_solid(leds, NUM_LEDS, emberColor(warmth, v));
  phase = wrapAdd(phase, speedStep(32, carryPhase), 720 * 16);
  warmPhase = wrapAdd(warmPhase, speedStep(1, carryWarm), 720 * 16);
}

// Night pattern: Red and amber embers fading in and out on black
void emberTwinkle(bool reset) {
  static TwinkleState state;
  twinkle(state, reset, TWINKLE_EMBER);
}

// Night pattern: One or two soft glows circling the structure, their colors slowly
// drifting between red and deep orange (opposite each other)
void amberOrbit(bool reset) {
  static long angle = 0;   // In 1/16ths of a ledAngle unit
  static int speed = 2;
  static int glows = 1;
  static int carry = 0;
  if (reset) {
    angle = random(256) * 16L;
    speed = random(2) ? 2 : -2;  // ~35 s per lap
    glows = 1 + random(2);
  }
  // The glows' colors drift slowly: one from red toward deep orange while the
  // other goes the other way (~6 minutes per cycle at 1x)
  static long warmPhase = 0;
  static int carryWarm = 0;
  warmPhase = wrapAdd(warmPhase, speedStep(1, carryWarm), 720 * 16);
  int warmA = (fixSin(warmPhase / 16) + 127) * 255 / 254;
  // All in 1/16ths of a ledAngle unit, so the glows glide between LEDs
  long period = 256L * 16 / glows;
  long width = period * 2 / 5;
  for (int i = 0; i < NUM_LEDS; i++) {
    if (ledSeg[i] == SEG_NONE) { leds[i] = CRGB::Black; continue; }
    long rel = ledAngle[i] * 16L - angle;
    long d = (rel % period + period) % period;
    d = min(d, period - d);
    byte v = 0;
    if (d < width) {
      long t = 255 * (width - d) / width;
      v = t * t / 255;
    }
    int glowIndex = ((rel + period / 2) % (256L * 16) + 256L * 16) % (256L * 16) / period;
    leds[i] = emberColor(glowIndex ? 255 - warmA : warmA, v);
  }
  angle = wrapAdd(angle, speedStep(speed, carry), 256 * 16);
}

// Night pattern: Slow waves drifting down the strings, deep orange at one end
// turning red at the other, slowly swapping; the ring glows as each wave arrives
void amberRipples(bool reset) {
  static long phase = 0;  // In 1/16ths of fixSin() units
  static long warmPhase = 0;
  static int carry = 0, carryWarm = 0;
  if (reset) {
    phase = random(720) * 16L;
    warmPhase = random(720) * 16L;
  }
  // The colors slowly swing between deep orange at A and deep orange at the ring
  warmPhase = wrapAdd(warmPhase, speedStep(1, carryWarm), 720 * 16);
  int swing = fixSin(warmPhase / 16);  // -127..127
  for (int i = 0; i < NUM_LEDS; i++) {
    if (ledSeg[i] == SEG_NONE) { leds[i] = CRGB::Black; continue; }
    // Interpolate between whole fixSin() units so the waves glide, not tick
    int a = phase / 16 + ledDown[i] * 1080 / 256;
    int f = phase % 16;
    int s = ((fixSin(a) * (16 - f) + fixSin(a + 1) * f) / 16) + 127;  // 0..254
    int warmth = 128 + (127 - ledDown[i]) * swing / 127;  // One end orange, the other red
    leds[i] = emberColor(warmth, s * s / 254);
  }
  // Stepping backward makes the waves move down, ~18 s each at 1x
  phase = wrapAdd(phase, speedStep(-11, carry), 720 * 16);
}

// Night pattern: A ring of ember light slowly slides down all six strings and lands
// on the hoop, each one a little redder or more amber than the last
void fallingEmbers(bool reset) {
  static int pos = 0;      // Leading edge, in 1/16ths of ledDown units
  static int speed = 5;
  static int warmth = 128;
  static int carry = 0;
  const int tail = 110;
  const int lead = 24;
  if (reset) {
    pos = -lead * 16;
    speed = 4 + random(3);  // ~12-18 s from A to the ring
    warmth = random(256);
  }
  for (int i = 0; i < NUM_LEDS; i++) {
    if (ledSeg[i] == SEG_NONE) { leds[i] = CRGB::Black; continue; }
    long d = pos - ledDown[i] * 16L;
    long t = 0;
    if (d < 0 && d > -lead * 16) t = 255 * (lead * 16L + d) / (lead * 16);
    else if (d >= 0 && d < tail * 16L) t = 255 * (tail * 16L - d) / (tail * 16);
    leds[i] = emberColor(warmth, t * t / 255);
  }
  pos += speedStep(speed, carry);
  if (pos / 16 > 255 + tail + 40) {  // Fully faded, plus a dark pause
    pos = -lead * 16;
    warmth = (warmth + 64 + random(128)) % 256;
  }
}

// ===== PATTERN LIST =====
// To add a pattern: write a function like the ones above, then add it here
// with its name. Patterns play in this order.

// Each pattern is a day pattern (auto mode plays these), a night pattern (night mode
// plays these) or a test pattern. Manual mode steps through all of them. Test
// patterns come first, so switching to manual starts on Layout.
enum PatternKind { DAY, NIGHT, TEST };

typedef void (*Pattern)(bool reset);
struct PatternEntry {
  Pattern fn;
  const char* name;
  PatternKind kind;
};

// Fixed play order, mixing color, black & white, and structure patterns. The screen
// numbers each kind separately: T1, T2 for test, 1.. for day, N1.. for night
// (patternNumber()).
const PatternEntry patternList[] = {
  { layoutTest,     "Layout", TEST },
  { mapCheck,       "Map Check", TEST },
  { solidColor,     "Solid" },
  { coneStripes,    "Cone Stripes" },
  { rainbowSpiral,  "Rainbow Spiral" },
  { starryNight,    "Starry Night" },
  { fallingRings,   "Falling Rings" },
  { rainbow,        "Rainbow" },
  { pinwheel,       "Pinwheel" },
  { ripples,        "Ripples" },
  { whiteComet,     "White Comet" },
  { risingRainbow,  "Rising Rainbow" },
  { bwStripes,      "B&W Stripes" },
  { slowOrbit,      "Slow Orbit" },
  { breathe,        "Breathe" },
  { bwSpiral,       "B&W Spiral" },
  { sineWaveChase,  "Sine Chase" },
  { stringsAndRing, "Strings & Ring" },
  { pastelTwinkle,  "Pastel Twinkle" },
  { emberBreathe,   "Ember Breathe", NIGHT },
  { emberTwinkle,   "Ember Twinkle", NIGHT },
  { amberOrbit,     "Amber Orbit", NIGHT },
  { amberRipples,   "Amber Ripples", NIGHT },
  { fallingEmbers,  "Falling Embers", NIGHT },
};
#define LAYOUT_PATTERN 0

#define ARRAY_SIZE(A) (sizeof(A) / sizeof((A)[0]))
#define NUM_PATTERNS ARRAY_SIZE(patternList)

uint8_t currentPattern = 0;
bool needsReset = true;  // Next render of currentPattern starts fresh

// Modes, in the order holding the Bottom button steps through them:
//   Auto: the day patterns, a new one every AUTO_PATTERN_MS
//   Night: the night patterns, a new one every NIGHT_PATTERN_MS
//   Manual: stays on one pattern; the M5 button steps through all of them
// A short press of A skips to the next pattern in any mode (in auto and night, the
// time on it starts over). Only the Bottom-button hold changes the mode: it's saved,
// so restarts and turning off and on keep it.
enum Mode { MODE_AUTO, MODE_NIGHT, MODE_MANUAL };
const char* modeNames[] = { "Auto", "Night", "Manual" };
#define AUTO_PATTERN_MS 60000
#define NIGHT_PATTERN_MS (5UL * 60 * 1000)
#define AUTO_OFF_MS (15UL * 60 * 1000)  // Turn off after 15 minutes with no button presses
#define MODE_PRESS_MS 1000  // Hold the bottom (power) button this long to change mode
#define OFF_PRESS_MS 1000   // Hold A this long (and release) to turn off; press A to turn on
#define SETUP_PRESS_MS 3000 // Hold the top button this long to open the WiFi setup hotspot,
                            // or, on the Layout pattern, to switch the hoop size
#define LOW_BATTERY_MV 3650 // While off on battery, below this: deep sleep (WiFi off)
Mode mode = MODE_AUTO;  // Saved in flash: only the Bottom-button hold changes it
unsigned long lastActivityTime = 0;  // Last button press or serial command, for auto-off
unsigned long patternStartTime = 0;

// Cross-fade state
bool isFading = false;
uint8_t fadeFromPattern = 0;
unsigned long fadeStartTime = 0;
CRGB ledsOld[NUM_LEDS];
bool fadeFromSnapshot = false;  // Fade from ledsSnap instead of the old pattern
CRGB ledsSnap[NUM_LEDS];

bool isNightPattern(int p) { return patternList[p].kind == NIGHT; }

// Whether the current mode plays pattern p (manual: all of them)
bool modePlays(int p) {
  if (mode == MODE_AUTO) return patternList[p].kind == DAY;
  if (mode == MODE_NIGHT) return patternList[p].kind == NIGHT;
  return true;
}

// Next pattern in the list that the current mode plays
void nextPattern() {
  int p = currentPattern;
  do p = (p + 1) % NUM_PATTERNS; while (!modePlays(p));
  goToPattern(p);
}

// Number shown for pattern p: "T1".. for test, "1".. for day, "N1".. for night
String patternNumber(int p) {
  int n = 0;
  for (int i = 0; i <= p; i++) if (patternList[i].kind == patternList[p].kind) n++;
  static const char* prefix[] = { "", "N", "T" };
  return prefix[patternList[p].kind] + String(n);
}

// Pattern for a number as shown on the screen ("T1" or "5"), or -1
int patternForNumber(const char *s) {
  for (int i = 0; i < NUM_PATTERNS; i++) {
    if (strcasecmp(s, patternNumber(i).c_str()) == 0) return i;
  }
  return -1;
}

// The first pattern the current mode plays
int firstModePattern() {
  for (int i = 0; i < NUM_PATTERNS; i++) if (modePlays(i)) return i;
  return 0;
}

// Changes made by hand (button, mode change, serial) switch at once; only the
// automatic changes in auto and night mode cross-fade
void cutToPattern(int p) {
  goToPattern(p);
  isFading = false;
}

void goToPattern(int p) {
  // Already mid-fade: fade from what's showing now (frozen), so nothing jumps
  fadeFromSnapshot = isFading;
  if (fadeFromSnapshot) for (int i = 0; i < NUM_LEDS; i++) ledsSnap[i] = leds[i];
  fadeFromPattern = currentPattern;
  currentPattern = p;
  patternStartTime = millis();
  saveSettings();
  needsReset = true;
  isFading = true;
  fadeStartTime = millis();
  Serial.printf("Pattern -> %s: %s\n", patternNumber(currentPattern).c_str(), patternList[currentPattern].name);
}

void renderPattern() {
  if (isFading) {
    unsigned long elapsed = millis() - fadeStartTime;
    unsigned long fadeMs = (isNightPattern(currentPattern) || isNightPattern(fadeFromPattern))
                               ? NIGHT_FADE_DURATION_MS : FADE_DURATION_MS;
    if (elapsed >= fadeMs) {
      isFading = false;
    } else {
      // Render the outgoing pattern, save it, then render the incoming one and blend
      if (fadeFromSnapshot) {
        for (int i = 0; i < NUM_LEDS; i++) ledsOld[i] = ledsSnap[i];
      } else {
        patternList[fadeFromPattern].fn(false);
        for (int i = 0; i < NUM_LEDS; i++) ledsOld[i] = leds[i];
      }
      patternList[currentPattern].fn(needsReset);
      needsReset = false;

      fract8 amount = (elapsed * 255) / fadeMs;
      for (int i = 0; i < NUM_LEDS; i++) {
        leds[i] = blend(ledsOld[i], leds[i], amount);
      }
      return;
    }
  }

  patternList[currentPattern].fn(needsReset);
  needsReset = false;
}

// ===== SAVED SETTINGS =====
// Brightness, speed and pattern are saved in flash whenever they change, and
// restored at power-up, along with auto/manual mode (only the Bottom-button hold changes
// it, never a restart or turning off and on). The pattern is saved by name, so adding or
// reordering patterns doesn't restore the wrong one.
void saveSettings() {
  prefs.begin("jlstate", false);
  prefs.putUChar("bright", brightnessIndex);
  prefs.putUChar("speed", speedIndex);
  prefs.putString("pattern", patternList[currentPattern].name);
  prefs.putUChar("mode", mode);
  prefs.end();
}

void loadSettings() {
  prefs.begin("jlstate", true);
  brightnessIndex = min((int)prefs.getUChar("bright", brightnessIndex), (int)NUM_BRIGHTNESS_LEVELS - 1);
  speedIndex = min((int)prefs.getUChar("speed", speedIndex), (int)NUM_SPEED_LEVELS - 1);
  String name = prefs.getString("pattern", "");
  mode = (Mode)min((int)prefs.getUChar("mode", MODE_AUTO), (int)MODE_MANUAL);
  prefs.end();

  currentPattern = firstModePattern();
  for (int i = 0; i < NUM_PATTERNS; i++) {
    if (name == patternList[i].name && modePlays(i)) currentPattern = i;
  }
}

// ===== OFF =====
// Holding A for 1 s turns the lights off. With WiFi set up it's a soft off: LEDs and
// screen dark, WiFi still connected so Google Home can turn it back on. Without WiFi,
// or on a low battery, it's a deep sleep instead:
// LEDs dark, screen off, and the ESP32 in deep sleep, drawing almost nothing. Pressing A wakes it, which restarts the sketch
// and restores the saved settings. The power-hold pin is kept high during sleep, or
// on battery the M5 would lose power entirely and need the power button to restart.
#define BTN_A_PIN GPIO_NUM_37
#define POWER_HOLD_PIN GPIO_NUM_4

// Waits (up to 3 s) for A to be released
void waitForRelease() {
  unsigned long start = millis();
  while (digitalRead(BTN_A_PIN) == LOW && millis() - start < 3000) delay(10);
  delay(50);
}

void turnOff() {
  saveSettings();
  fill_solid(outLeds, NUM_LEDS, CRGB::Black);
  FastLED.show();
  M5.Display.setBrightness(0);
  M5.Display.sleep();
  Serial.println("Off. Press A to turn back on.");
  Serial.flush();

  // Wait for A to be released, or it would wake straight away
  waitForRelease();

  // Keep the LED data line low and the power held on through deep sleep
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  gpio_hold_en((gpio_num_t)LED_PIN);
  gpio_hold_en(POWER_HOLD_PIN);
  gpio_deep_sleep_hold_en();

  esp_sleep_enable_ext0_wakeup(BTN_A_PIN, 0);  // Wake when A goes low (pressed)
  esp_deep_sleep_start();
}

bool batteryLow() {
  int mv = M5.Power.getBatteryVoltage();
  return mv > 1000 && mv < LOW_BATTERY_MV;  // Ignore nonsense readings
}

uint8_t screenBrightness = 0;  // Restored when turned back on

void powerOff(const char *why) {
  Serial.printf("Off (%s)\n", why);
  if (!netConfigured() || batteryLow()) turnOff();  // Deep sleep; doesn't return
  lightsOn = false;
  saveSettings();
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  isFading = false;
  screenBrightness = M5.Display.getBrightness();
  M5.Display.setBrightness(0);
  M5.Display.sleep();
}

void powerOn() {
  if (lightsOn) return;
  lightsOn = true;
  patternStartTime = millis();
  lastActivityTime = millis();
  needsReset = true;
  M5.Display.wakeup();
  M5.Display.setBrightness(screenBrightness);
  Serial.println("On");
  updateDisplay();
}

// Shown once A has been held long enough to turn off on release
void showHoldScreen() {
  M5.Display.fillScreen(BLACK);
  M5.Display.setTextColor(WHITE);
  M5.Display.setTextSize(2);
  M5.Display.drawString("Release to", 10, 40);
  M5.Display.drawString("turn OFF", 10, 66);
}

// ===== DISPLAY =====
// Screen is 240x135 in landscape
void updateDisplay() {
  if (!tuning && SHOWING) {
    M5.Display.fillScreen(DARKGREEN);
    M5.Display.setTextColor(WHITE);
    M5.Display.setTextSize(2);
    M5.Display.drawString("SHOWING", 10, 6);
    M5.Display.setTextColor(YELLOW);
    if (showSeg >= 0) M5.Display.drawString(String("Segment ") + segmentNames[showSeg], 10, 34);
    else if (showRun >= 0) M5.Display.drawString("Run " + String(showRun + 1), 10, 34);
    else M5.Display.drawString("Pixel " + String(showPixel) + " from top", 10, 34);
    M5.Display.setTextColor(WHITE);
    M5.Display.setTextSize(1);
    if (showPixel < 0) M5.Display.drawString("Green = start, red = end", 10, 70);
    M5.Display.drawString("A: back to patterns", 10, 110);
    return;
  }
  if (tuning) {
    bool flip;
    uint8_t seg = segmentFor(runs[tuneRun].from, runs[tuneRun].to, flip);
    M5.Display.fillScreen(MAROON);
    M5.Display.setTextColor(WHITE);
    M5.Display.setTextSize(2);
    M5.Display.drawString("TUNING " + String(tuneRun + 1) + "/" + String(NUM_RUNS), 10, 6);
    M5.Display.setTextColor(YELLOW);
    M5.Display.drawString(String(nodeNames[runs[tuneRun].from]) + " -> " + nodeNames[runs[tuneRun].to] +
                          "  (" + segmentNames[seg] + ")", 10, 34);
    M5.Display.setTextColor(WHITE);
    M5.Display.drawString("LEDs " + String(runs[tuneRun].start) + " - " + String(runs[tuneRun].end), 10, 62);
    M5.Display.setTextSize(1);
    M5.Display.drawString("Use serial monitor. A: accept", 10, 110);
    return;
  }

  M5.Display.fillScreen(NAVY);
  M5.Display.setTextColor(WHITE);

  M5.Display.setTextSize(2);
  M5.Display.drawString(LIGHT_NAME, 10, 6);
  static const char* modeLabels[] = { "AUTO", "NIGHT", "MAN" };
  static const uint16_t modeColors[] = { GREEN, RED, ORANGE };
  M5.Display.setTextColor(modeColors[mode]);
  M5.Display.drawRightString(modeLabels[mode], 234, 6);

  M5.Display.setTextColor(YELLOW);
  M5.Display.drawString(patternNumber(currentPattern) + " " + patternList[currentPattern].name, 10, 34);

  // Brightness and speed: label plus one box per level, filled up to the current level
  M5.Display.setTextColor(WHITE);
  M5.Display.drawString("Bright", 10, 60);
  M5.Display.drawString("Speed", 10, 84);
  for (int i = 0; i < 6; i++) {
    int x = 96 + i * 23;
    if (i <= brightnessIndex) M5.Display.fillRect(x, 60, 19, 14, YELLOW);
    else M5.Display.drawRect(x, 60, 19, 14, WHITE);
    if (i <= speedIndex) M5.Display.fillRect(x, 84, 19, 14, CYAN);
    else M5.Display.drawRect(x, 84, 19, 14, WHITE);
  }

  M5.Display.setTextSize(1);
  if (netStatus == NET_SETUP) {
    M5.Display.setTextColor(YELLOW);
    M5.Display.drawString("WiFi setup: join '" LIGHT_NAME " Setup'", 4, 110);
    M5.Display.setTextColor(WHITE);
  } else if (currentPattern == LAYOUT_PATTERN) {
    M5.Display.setTextColor(YELLOW);
    M5.Display.drawString(String("Hoop ") + hoopName() + "   Top hold 3 s: change hoop", 4, 110);
    M5.Display.setTextColor(WHITE);
  } else {
    M5.Display.drawString("M5 hold: off   Bottom hold: auto/night/man", 4, 110);
  }
  M5.Display.drawString("v" VERSION " by zatar", 10, 122);
  static const char *netNames[] = { "", "WiFi setup", "WiFi...", "No server", "Online" };
  static const uint16_t netColors[] = { WHITE, YELLOW, ORANGE, ORANGE, GREEN };
  M5.Display.setTextColor(netColors[netStatus]);
  M5.Display.drawRightString(netNames[netStatus], 234, 122);
}

void setSpeed(int index) {
  speedIndex = index;
  saveSettings();
  Serial.printf("Speed -> %d/%d (%d.%02dx)\n", speedIndex + 1, NUM_SPEED_LEVELS,
                speedLevels[speedIndex] / 16, speedLevels[speedIndex] % 16 * 100 / 16);
}

void nextSpeed() {
  setSpeed((speedIndex + 1) % NUM_SPEED_LEVELS);
}

// Manual mode starts on the Layout test pattern; auto and night start on their first
// pattern unless the current one is already theirs
void setMode(int m) {  // A Mode (int, so the Arduino builder's prototype compiles)
  mode = (Mode)m;
  patternStartTime = millis();  // Full time on this pattern before moving on
  Serial.printf("%s mode\n", modeNames[mode]);
  if (mode == MODE_MANUAL) cutToPattern(LAYOUT_PATTERN);
  else if (!modePlays(currentPattern)) cutToPattern(firstModePattern());
  saveSettings();  // goToPattern() saves too, but not when the pattern stays
}

// Bottom-button hold: auto -> night -> manual -> auto
void nextMode() {
  setMode((mode + 1) % 3);
}

void nextBrightness() {
  setBrightnessLevel((brightnessIndex + 1) % NUM_BRIGHTNESS_LEVELS);
}

void setBrightnessLevel(int index) {
  brightnessIndex = index;
  saveSettings();
  Serial.printf("Brightness -> %d/%d (%d)\n", brightnessIndex + 1, NUM_BRIGHTNESS_LEVELS,
                brightnessLevels[brightnessIndex]);
}

// ===== MAP STORAGE =====
// Only the start/end of each run are saved, so a change to the strand path in
// defaultRuns[] (different number of runs) makes old saved values be ignored.

void loadRuns() {
  memcpy(runs, defaultRuns, sizeof(runs));
  int16_t saved[NUM_RUNS * 3];  // start, end, skip per run
  prefs.begin("jlmap", true);
  size_t len = prefs.getBytesLength("runs");
  int fields = (len == sizeof(saved)) ? 3 : (len == NUM_RUNS * 2 * sizeof(int16_t)) ? 2 : 0;
  if (fields) {  // Older saves have start and end only
    prefs.getBytes("runs", saved, len);
    for (int r = 0; r < NUM_RUNS; r++) {
      runs[r].start = saved[r * fields];
      runs[r].end = saved[r * fields + 1];
      if (fields == 3) runs[r].skip = saved[r * fields + 2];
    }
    Serial.println("Loaded tuned map from flash");
  }
  prefs.end();
  buildMap();
}

void saveRuns() {
  int16_t saved[NUM_RUNS * 3];
  for (int r = 0; r < NUM_RUNS; r++) {
    saved[r * 3] = runs[r].start;
    saved[r * 3 + 1] = runs[r].end;
    saved[r * 3 + 2] = runs[r].skip;
  }
  prefs.begin("jlmap", false);
  prefs.putBytes("runs", saved, sizeof(saved));
  prefs.end();
  Serial.println("Map saved to flash");
}

void resetRuns() {
  prefs.begin("jlmap", false);
  prefs.clear();
  prefs.end();
  memcpy(runs, defaultRuns, sizeof(runs));
  buildMap();
  Serial.println("Map reset to defaults");
}

// Hoop size: the 9.5" map (defaultRuns[]), the 10.5" starting map (hoop105Runs[]),
// or "tuned" if the map has been changed from either. Holding the Top button while
// the Layout pattern shows switches between 9.5" and 10.5" (and drops any tuning).
const char* hoopName() {
  if (memcmp(runs, defaultRuns, sizeof(runs)) == 0) return "9.5\"";
  if (memcmp(runs, hoop105Runs, sizeof(runs)) == 0) return "10.5\"";
  return "tuned";
}

void setHoop105() {
  memcpy(runs, hoop105Runs, sizeof(runs));
  buildMap();
  saveRuns();
  needsReset = true;
  Serial.println("Map set for a 10.5\" hoop (see " BUILD_GUIDE ")");
}

void toggleHoop() {
  if (memcmp(runs, hoop105Runs, sizeof(runs)) == 0) resetRuns();
  else setHoop105();
  needsReset = true;
}

// Prints the map as C code, ready to paste over defaultRuns[]
void printRuns() {
  Serial.println("\nconst Run defaultRuns[] = {");
  for (int r = 0; r < NUM_RUNS; r++) {
    if (r > 0 && runs[r].from == NODE_A && runs[r - 1].to == NODE_A &&
        runs[r].start != runs[r - 1].end + 1) {
      Serial.println("  // Gap");
    }
    Serial.printf("  {%s, %s, %3d, %3d, %d},  // %s -> %s, %d LEDs\n",
                  runs[r].from == NODE_A ? "NODE_A" : nodeNames[runs[r].from],
                  runs[r].to == NODE_A ? "NODE_A" : nodeNames[runs[r].to],
                  runs[r].start, runs[r].end, runs[r].skip,
                  nodeNames[runs[r].from], nodeNames[runs[r].to],
                  runs[r].end - runs[r].start + 1);
  }
  Serial.println("};");
}

// ===== SERIAL TUNER =====
// Type "tune" in the serial monitor (115200 baud, line ending on). Steps through each
// run in strand order: the run being tuned is white with its first LED green and
// last LED red; everything else shows dimly in its Layout color. Changing a
// run's end also moves the next run's start (and vice versa) if they were touching.
void printTuneRun() {
  bool flip;
  uint8_t seg = segmentFor(runs[tuneRun].from, runs[tuneRun].to, flip);
  Serial.printf("\nRun %d/%d: %s -> %s   (segment %s, %s in Layout)\n",
                tuneRun + 1, NUM_RUNS, nodeNames[runs[tuneRun].from], nodeNames[runs[tuneRun].to],
                segmentNames[seg], segmentColorNames[seg]);
  Serial.printf("  start %d, end %d (%d LEDs)\n", runs[tuneRun].start, runs[tuneRun].end,
                runs[tuneRun].end - runs[tuneRun].start + 1);
  Serial.printf("  Green should be the first LED after %s, red the last LED before %s.\n",
                nodeNames[runs[tuneRun].from], nodeNames[runs[tuneRun].to]);
  Serial.println("  Enter/y = accept, s N = set start, e N = set end, N M = set both,");
  Serial.println("  b = back, q = finish");
}

void startTuning() {
  showSeg = showRun = showPixel = -1;
  tuning = true;
  tuneRun = 0;
  isFading = false;
  printTuneRun();
}

void finishTuning() {
  tuning = false;
  needsReset = true;
  saveRuns();
  printRuns();
  Serial.println("Tuning done. Paste the table above over defaultRuns[] to make it permanent.");
}

// Returns false (and changes nothing) if the new value would make a run invalid
bool setRunStart(int r, int v) {
  int prev = r - 1;
  bool linked = prev >= 0 && runs[prev].end == runs[r].start - 1;
  if (v < 0 || v > runs[r].end) return false;
  if (linked && v - 1 < runs[prev].start) return false;
  runs[r].start = v;
  if (linked) runs[prev].end = v - 1;
  return true;
}

bool setRunEnd(int r, int v) {
  int next = r + 1;
  bool linked = next < NUM_RUNS && runs[next].start == runs[r].end + 1;
  if (v >= NUM_LEDS || v < runs[r].start) return false;
  if (linked && v + 1 > runs[next].end) return false;
  runs[r].end = v;
  if (linked) runs[next].start = v + 1;
  return true;
}

void renderTune() {
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = (ledSeg[i] == SEG_NONE) ? CRGB::Black : segmentColor(ledSeg[i], 130);
  }
  for (int i = runs[tuneRun].start; i <= runs[tuneRun].end; i++) leds[i] = CRGB::White;
  leds[runs[tuneRun].start] = CRGB(0, 255, 0);
  leds[runs[tuneRun].end] = CRGB::Red;
}

// ===== SEGMENT VIEWER =====
// "show A-5" lights every run covering that segment; "run 14" lights one run.
// Lit runs are white with green at the segment's start and red at its end, as the
// map understands them: strings start at the top (A); ring arcs start at the
// lower-numbered point (6-1 starts at 6). A run with green in the wrong place is
// mapped backwards. "off" or the A button goes back to the patterns.

// Parses "A-5", "5-a", "a5", "1-2", "2 1"... into a segment; returns SEG_NONE if invalid
uint8_t parseSegment(const char *str) {
  int nodes[2], n = 0;
  for (const char *c = str; *c && n < 2; c++) {
    if (*c == 'a' || *c == 'A') nodes[n++] = NODE_A;
    else if (*c >= '1' && *c <= '0' + NUM_POINTS) nodes[n++] = *c - '0';
    else if (*c != '-' && *c != ' ') return SEG_NONE;
  }
  if (n != 2 || nodes[0] == nodes[1]) return SEG_NONE;
  if (nodes[0] != NODE_A && nodes[1] != NODE_A) {
    // Ring points must be neighbors
    if (nodes[1] != nodes[0] % NUM_POINTS + 1 && nodes[0] != nodes[1] % NUM_POINTS + 1) return SEG_NONE;
  }
  bool flip;
  return segmentFor(nodes[0], nodes[1], flip);
}

bool runIsShown(int r) {
  if (showRun >= 0) return r == showRun;
  bool flip;
  return showSeg >= 0 && segmentFor(runs[r].from, runs[r].to, flip) == showSeg;
}

void printShownRun(int r) {
  bool flip;
  uint8_t seg = segmentFor(runs[r].from, runs[r].to, flip);
  // Start/end LEDs in segment order (green/red)
  int first = flip ? runs[r].end : runs[r].start;
  int last = flip ? runs[r].start : runs[r].end;
  Serial.printf("  Run %d: %s -> %s, LEDs %d-%d (%d). Segment %s: green = LED %d, red = LED %d\n",
                r + 1, nodeNames[runs[r].from], nodeNames[runs[r].to],
                runs[r].start, runs[r].end, runs[r].end - runs[r].start + 1,
                segmentNames[seg], first, last);
}

void startShow(int seg, int run) {
  showSeg = seg;
  showRun = run;
  showPixel = -1;
  isFading = false;
  if (seg >= 0) {
    Serial.printf("\nShowing segment %s (%s). Green = %s, red = %s\n", segmentNames[seg],
                  IS_STRING(seg) ? "string" : "ring arc",
                  IS_STRING(seg) ? "top (A)" : "lower-numbered point",
                  IS_STRING(seg) ? "bottom (ring)" : "higher-numbered point");
  } else {
    Serial.printf("\nShowing run %d\n", run + 1);
  }
  for (int r = 0; r < NUM_RUNS; r++) {
    if (runIsShown(r)) printShownRun(r);
  }
}

void stopShow() {
  showSeg = showRun = showPixel = -1;
  needsReset = true;
}

// LED index of slot p (0 = top, after skipping hidden LEDs) on string run r,
// or -1 if there is no LED there
int stringPixel(int r, int p) {
  p += runs[r].skip;
  if (p < 0 || p > runs[r].end - runs[r].start) return -1;
  return (runs[r].to == NODE_A) ? runs[r].end - p : runs[r].start + p;
}

bool isStringRun(int r) {
  return runs[r].from == NODE_A || runs[r].to == NODE_A;
}

void startPixel(int p) {
  showSeg = showRun = -1;
  showPixel = p;
  isFading = false;
  Serial.printf("\nPixel %d from the top on every string (+ / - to step, skip R K to shift):\n", p);
  for (int r = 0; r < NUM_RUNS; r++) {
    if (!isStringRun(r)) continue;
    int string = (runs[r].from == NODE_A ? runs[r].to : runs[r].from);
    int led = stringPixel(r, p);
    int n = runs[r].end - runs[r].start + 1;
    Serial.printf("  A-%d (run %2d, %2d LEDs, skip %2d): ", string, r + 1, n, runs[r].skip);
    if (led >= 0) Serial.printf("LED %d\n", led);
    else if (p + runs[r].skip < 0) Serial.println("gap at top, not lit");
    else Serial.println("past the bottom, not lit");
  }
}

void renderShow() {
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  if (showPixel >= 0) {
    for (int r = 0; r < NUM_RUNS; r++) {
      int led = isStringRun(r) ? stringPixel(r, showPixel) : -1;
      if (led >= 0) leds[led] = CRGB::White;
    }
    return;
  }
  for (int r = 0; r < NUM_RUNS; r++) {
    if (!runIsShown(r)) continue;
    bool flip;
    segmentFor(runs[r].from, runs[r].to, flip);
    for (int i = runs[r].start; i <= runs[r].end; i++) leds[i] = CRGB::White;
    leds[flip ? runs[r].end : runs[r].start] = CRGB(0, 255, 0);
    leds[flip ? runs[r].start : runs[r].end] = CRGB::Red;
  }
}

// Commands shared by the serial monitor and remote control (Google Home). Returns
// false if it isn't one. Anything but "power off" also turns the lights on.
//   power on | power off | power toggle | next | auto | manual
//   pattern N | pattern NAME | bright N | bright + | bright - | speed N | speed + | speed -
int levelArg(const char *arg, int current, int count) {
  if (strcmp(arg, "+") == 0) return min(current + 1, count - 1);
  if (strcmp(arg, "-") == 0) return max(current - 1, 0);
  int n = atoi(arg);
  return (n >= 1 && n <= count) ? n - 1 : -1;
}

bool handleControl(const char *cmd) {
  lastActivityTime = millis();
  if (strcasecmp(cmd, "power off") == 0) {
    if (lightsOn) powerOff("remote");
    return true;
  }
  if (strcasecmp(cmd, "power toggle") == 0) {
    if (lightsOn) powerOff("remote");
    else powerOn();
    return true;
  }

  bool ok = true;
  int n;
  if (strcasecmp(cmd, "power on") == 0) {
    powerOn();
  } else if (strcasecmp(cmd, "next") == 0) {
    powerOn();
    nextPattern();  // Stays in the same mode, like the A button
    isFading = false;  // By hand: no cross-fade
  } else if (strcasecmp(cmd, "auto") == 0 || strcasecmp(cmd, "night") == 0 ||
             strcasecmp(cmd, "manual") == 0) {
    powerOn();
    Mode want = (tolower(*cmd) == 'a') ? MODE_AUTO : (tolower(*cmd) == 'n') ? MODE_NIGHT : MODE_MANUAL;
    if (mode != want) setMode(want);
  } else if (strncasecmp(cmd, "pattern ", 8) == 0) {
    const char *arg = cmd + 8;
    int p = -1;
    for (int i = 0; i < NUM_PATTERNS; i++) {
      if (strcasecmp(arg, patternList[i].name) == 0) p = i;
    }
    if (p < 0) p = patternForNumber(arg);
    if (p < 0) return false;
    powerOn();
    mode = MODE_MANUAL;
    if (p != currentPattern) cutToPattern(p);
    else saveSettings();
  } else if (strncasecmp(cmd, "bright ", 7) == 0) {
    if ((n = levelArg(cmd + 7, brightnessIndex, NUM_BRIGHTNESS_LEVELS)) < 0) return false;
    powerOn();
    setBrightnessLevel(n);
  } else if (strncasecmp(cmd, "speed ", 6) == 0) {
    if ((n = levelArg(cmd + 6, speedIndex, NUM_SPEED_LEVELS)) < 0) return false;
    powerOn();
    setSpeed(n);
  } else {
    ok = false;
  }
  if (ok && lightsOn) updateDisplay();
  return ok;
}

void printHelp() {
  Serial.println("Commands: tune = tune the LED map, map = print the map,");
  Serial.println("          reset = forget tuned map and use the defaults in the code (9.5\" hoop),");
  Serial.println("          hoop 10.5 / hoop 9.5 = use the map for that hoop size (" BUILD_GUIDE "),");
  Serial.println("          hoop = show which map is in use");
  Serial.println("          show A-5 / show 1-2 = light a segment, run N = light run N (" RUN_RANGE "),");
  Serial.println("          pixel N = light pixel N (0 = top) on every string, then + / - to step,");
  Serial.println("          skip R K = hide K LEDs at the top of string run R (negative: gap),");
  Serial.println("          off = back to patterns");
  Serial.println("Control:  power on / power off, next, auto, night, manual, pattern N (or name),");
  Serial.println("          bright N / + / -, speed N / + / - (levels 1-6)");
#if REMOTE_ENABLED
  Serial.println("WiFi:     wifi = status, wifi setup = open setup hotspot, wifi forget");
#endif
}

void handleCommand(char *cmd) {
  lastActivityTime = millis();
  while (*cmd == ' ') cmd++;
  int a, b;

  if (!tuning && !SHOWING && handleControl(cmd)) return;

  if (!tuning) {
    if (strcasecmp(cmd, "wifi") == 0) {
      static const char *names[] = { "off (no secrets.h)", "setup hotspot open", "connecting to WiFi",
                                     "WiFi ok, can't reach the MQTT broker", "online" };
      Serial.printf("WiFi: %s\n", names[netStatus]);
    }
    else if (strcasecmp(cmd, "wifi setup") == 0) netStartSetup();
    else if (strcasecmp(cmd, "wifi forget") == 0) netForget();
    else if (strcasecmp(cmd, "tune") == 0) startTuning();
    else if (strcasecmp(cmd, "map") == 0) printRuns();
    else if (strcasecmp(cmd, "reset") == 0) resetRuns();
    else if (strcasecmp(cmd, "hoop 10.5") == 0) setHoop105();
    else if (strcasecmp(cmd, "hoop 9.5") == 0) resetRuns();
    else if (strcasecmp(cmd, "hoop") == 0) Serial.printf("Hoop map: %s\n", hoopName());
    else if (strcasecmp(cmd, "off") == 0) stopShow();
    else if (strcasecmp(cmd, "fps") == 0) {
      fpsStartCount = showCount;
      fpsStartTime = millis();
    }
    else if (strncasecmp(cmd, "show ", 5) == 0) {
      uint8_t seg = parseSegment(cmd + 5);
      if (seg == SEG_NONE) Serial.println("  ?? Segment should be like A-5 or 1-2");
      else startShow(seg, -1);
    } else if (sscanf(cmd, "skip %d %d", &a, &b) == 2) {
      int r = a - 1;
      if (r < 0 || r >= (int)NUM_RUNS || !isStringRun(r)) {
        Serial.println("  ?? skip R K: R must be a string run (see the pixel listing)");
      } else if (b >= runs[r].end - runs[r].start + 1 || b < -20) {
        Serial.println("  ?? Skip must be less than the run's LED count (and at least -20)");
      } else {
        runs[r].skip = b;
        buildMap();
        saveRuns();
        startPixel(showPixel >= 0 ? showPixel : 0);
      }
    } else if (sscanf(cmd, "pixel %d", &a) == 1) {
      if (a < 0) Serial.println("  ?? Pixel should be 0 or more");
      else startPixel(a);
    } else if (showPixel >= 0 && strcmp(cmd, "+") == 0) {
      startPixel(showPixel + 1);
    } else if (showPixel >= 0 && strcmp(cmd, "-") == 0) {
      startPixel(max(showPixel - 1, 0));
    } else if (sscanf(cmd, "run %d", &a) == 1) {
      if (a < 1 || a > (int)NUM_RUNS) Serial.printf("  ?? Run should be 1-%d\n", NUM_RUNS);
      else startShow(-1, a - 1);
    }
    else if (*cmd) printHelp();
    updateDisplay();
    return;
  }

  bool ok = true;
  if (*cmd == 0 || strcasecmp(cmd, "y") == 0) {
    if (++tuneRun >= NUM_RUNS) { finishTuning(); updateDisplay(); return; }
  } else if (strcasecmp(cmd, "b") == 0) {
    if (tuneRun > 0) tuneRun--;
  } else if (strcasecmp(cmd, "q") == 0) {
    finishTuning();
    updateDisplay();
    return;
  } else if (sscanf(cmd, "s %d", &a) == 1) {
    ok = setRunStart(tuneRun, a);
  } else if (sscanf(cmd, "e %d", &a) == 1) {
    ok = setRunEnd(tuneRun, a);
  } else if (sscanf(cmd, "%d %d", &a, &b) == 2) {
    // Set the end first when moving the run later, so start never passes end
    if (a > runs[tuneRun].end) ok = setRunEnd(tuneRun, b) && setRunStart(tuneRun, a);
    else ok = setRunStart(tuneRun, a) && setRunEnd(tuneRun, b);
  } else {
    ok = false;
  }

  if (!ok) Serial.println("  ?? Not valid here (out of range, or would overlap a neighbor)");
  buildMap();
  printTuneRun();
  updateDisplay();
}

// Reads a line at a time; accepts \n, \r or \r\n line endings
void handleSerial() {
  static char line[40];
  static int len = 0;
  static bool lastWasCR = false;

  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      bool skip = (c == '\n' && lastWasCR);
      lastWasCR = (c == '\r');
      if (skip) continue;
      line[len] = 0;
      len = 0;
      handleCommand(line);
    } else {
      lastWasCR = false;
      if (len < (int)sizeof(line) - 1) line[len++] = c;
    }
  }
}

// ===== SETUP / LOOP =====
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(1);

  // Release the pins held through deep sleep (see turnOff())
  bool wokeFromOff = (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0);
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis(POWER_HOLD_PIN);
  gpio_hold_dis((gpio_num_t)LED_PIN);

  Serial.begin(115200);

  // Gamma, brightness, color correction and dithering are all done in showLeds()
  FastLED.addLeds<CHIPSET, LED_PIN, COLOR_ORDER>(outLeds, NUM_LEDS);
  FastLED.setBrightness(255);
  FastLED.setDither(DISABLE_DITHER);
  fill_solid(outLeds, NUM_LEDS, CRGB::Black);
  FastLED.show();

  randomSeed(esp_random());
  loadRuns();

  loadSettings();
  initOutput();
  patternStartTime = millis();
  M5.BtnA.setHoldThresh(OFF_PRESS_MS);  // Shorter presses count as clicks (next pattern)
  M5.BtnPWR.setHoldThresh(MODE_PRESS_MS);
  M5.BtnB.setHoldThresh(SETUP_PRESS_MS);
  lastActivityTime = millis();

  // After waking with A, wait for it to be released so that press isn't
  // taken as "next pattern"
  if (wokeFromOff) {
    // Waking leaves the A pin in RTC mode, where normal reads always see "pressed"
    rtc_gpio_deinit(BTN_A_PIN);
    pinMode(BTN_A_PIN, INPUT);
    waitForRelease();
    M5.update();
  }

  netBegin();
  updateDisplay();
  Serial.println(LIGHT_NAME " v" VERSION " ready! M5: next pattern (hold: off), top: brightness, bottom: speed (hold: auto/night/manual)");
  Serial.printf("Restart reason: %d (1 = power on, 3 = software, 4 = crash, 8 = deep sleep wake, 9 = brownout)\n",
                (int)esp_reset_reason());
  Serial.printf("%s mode, starting with %s, brightness %d/%d, speed %d/%d\n",
                modeNames[mode], patternList[currentPattern].name,
                brightnessIndex + 1, NUM_BRIGHTNESS_LEVELS, speedIndex + 1, NUM_SPEED_LEVELS);
  printHelp();
}

void loop() {
  // Animation advances and the strip is sent once every FRAME_MS (~60 Hz). The
  // dithering is spatial, so refreshing faster gains nothing, and with WiFi on, a
  // strip that's always mid-send is more exposed to glitches (see upload.sh)
  static unsigned long lastFrameTime = 0;
  unsigned long now = millis();
  if (now - lastFrameTime < FRAME_MS) {
    delay(1);
    return;
  }
  // Keep an even frame rate; resync if we fall far behind
  lastFrameTime = (now - lastFrameTime > 4 * FRAME_MS) ? now : lastFrameTime + FRAME_MS;

  handleSerial();
  netPoll();
  M5.update();

  // Redraw when the WiFi status changes
  static NetStatus shownNet = netStatus;
  if (netStatus != shownNet) {
    shownNet = netStatus;
    if (lightsOn) updateDisplay();
  }

  // Off but listening: dark, and only a press of A (or a remote command) turns it on
  if (!lightsOn) {
    if (M5.BtnA.wasReleased()) powerOn();
    static unsigned long lastBatteryCheck = 0;
    if (millis() - lastBatteryCheck > 30000) {
      lastBatteryCheck = millis();
      if (batteryLow()) {
        Serial.println("Battery low");
        turnOff();  // Deep sleep; doesn't return
      }
    }
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    showLeds();
    return;
  }

  if (M5.BtnA.wasClicked()) {
    if (tuning) {
      char accept[] = "";
      handleCommand(accept);
    } else if (SHOWING) {
      stopShow();
    } else {
      nextPattern();  // Stays in the same mode; nextPattern() restarts the mode's timer
      isFading = false;  // By hand: no cross-fade
    }
    updateDisplay();
  }
  // Long press of A: off when released (the screen says so once it's held long enough)
  static bool holdingForOff = false;
  if (M5.BtnA.isPressed() && !holdingForOff && M5.BtnA.pressedFor(OFF_PRESS_MS)) {
    holdingForOff = true;
    showHoldScreen();
  }
  if (M5.BtnA.wasReleased()) {
    if (holdingForOff) {
      holdingForOff = false;
      powerOff("button");
      return;
    }
  }
  if (holdingForOff) {  // About to turn off: go dark now
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    showLeds();
    return;
  }
  unsigned long patternMs = (mode == MODE_NIGHT) ? NIGHT_PATTERN_MS : AUTO_PATTERN_MS;
  if (mode != MODE_MANUAL && !tuning && !SHOWING && millis() - patternStartTime >= patternMs) {
    nextPattern();
    updateDisplay();
  }
  if (M5.BtnB.wasClicked()) {
    nextBrightness();
    updateDisplay();
  }
  if (M5.BtnB.wasHold()) {
    if (currentPattern == LAYOUT_PATTERN) toggleHoop();  // Hoop size, no computer needed
    else netStartSetup();
    updateDisplay();
  }
  // Bottom (power) button: click = speed, hold 1 s = next mode (wasHold() fires at
  // 1 s while still held, so the screen changes at once). Holding it
  // ~6 s still powers the M5 off in hardware.
  if (M5.BtnPWR.wasClicked()) {
    nextSpeed();
    updateDisplay();
  }
  if (M5.BtnPWR.wasHold() && !tuning && !SHOWING) {
    nextMode();
    updateDisplay();
  }

  // Any button press counts as activity (as do serial and remote commands);
  // auto-off after 15 minutes without any
  if (M5.BtnA.wasPressed() || M5.BtnB.wasPressed() || M5.BtnPWR.wasPressed()) {
    lastActivityTime = millis();
  }
  if (millis() - lastActivityTime >= AUTO_OFF_MS) {
    powerOff("15 minutes without button presses");
    showLeds();
    return;
  }

  if (tuning) renderTune();
  else if (SHOWING) renderShow();
  else renderPattern();
  showLeds();
}
