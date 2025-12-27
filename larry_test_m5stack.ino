// LED Pattern Effects for M5Stack Stick C Plus 2
// Ported from LPD8806-based headband code to WS2812B LEDs
//
// Hardware: M5Stack Stick C Plus 2 + 100 WS2812B LEDs on GPIO 32
// Libraries needed:
//   - M5StickCPlus2 (install via Library Manager)
//   - FastLED (install via Library Manager)

#include <M5StickCPlus2.h>
#include <FastLED.h>

// LED Strip Configuration
#define LED_PIN     32       // GPIO pin for LED data
#define NUM_LEDS    100      // Number of LEDs in your strip
#define LED_TYPE    WS2812B  // LED strip type
#define COLOR_ORDER GRB      // Color order (may need to adjust to RGB depending on your strip)
#define BRIGHTNESS  96       // Global brightness (0-255) - ~38% for better visibility

// FastLED array
CRGB leds[NUM_LEDS];

// Forward declarations for effect functions
void renderEffect00(byte idx);
void renderEffect01(byte idx);
void renderEffect02(byte idx);
void renderEffect03(byte idx);
void renderAlpha00(void);
void renderAlpha01(void);
void renderAlpha02(void);
long hsv2rgb(long h, byte s, byte v);
signed char fixSin(int angle);
signed char fixCos(int angle);

// Same effect system as original code
byte imgData[2][NUM_LEDS * 3], // Data for 2 strips worth of imagery
     alphaMask[NUM_LEDS],      // Alpha channel for compositing images
     backImgIdx = 0,            // Index of 'back' image (always 0 or 1)
     fxIdx[3];                  // Effect # for back & front images + alpha
int  fxVars[3][50],             // Effect instance variables
     tCounter   = -1,           // Countdown to next transition
     transitionTime;            // Duration (in frames) of current transition

// Effect function declarations
void (*renderEffect[])(byte) = {
  renderEffect00,
  renderEffect01,
  renderEffect02,
  renderEffect03 },
(*renderAlpha[])(void)  = {
  renderAlpha00,
  renderAlpha01,
  renderAlpha02 };

// Removed timer system - using simple delay() instead to avoid interrupt conflicts

void setup() {
  // Initialize Serial for debugging
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n=== LED Effects Starting ===");

  // Initialize M5Stack
  auto cfg = M5.config();
  StickCP2.begin(cfg);
  StickCP2.Display.setRotation(3);
  StickCP2.Display.fillScreen(BLACK);
  StickCP2.Display.setTextColor(WHITE);
  StickCP2.Display.setTextSize(2);  // Increased from 1 to 2
  StickCP2.Display.setCursor(0, 0);
  StickCP2.Display.println("LED");
  StickCP2.Display.println("Effects");
  Serial.println("Display initialized");

  // Initialize FastLED
  Serial.printf("Initializing FastLED: %d LEDs on GPIO %d\n", NUM_LEDS, LED_PIN);
  Serial.println("Step 1: About to call FastLED.addLeds()...");
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  Serial.println("Step 2: FastLED.addLeds() completed");

  Serial.printf("Step 3: Setting brightness to %d\n", BRIGHTNESS);
  FastLED.setBrightness(BRIGHTNESS);
  Serial.println("Step 4: Brightness set successfully");

  // Test pattern - set first 3 LEDs to RGB
  Serial.println("Step 5: Setting test pattern...");
  leds[0] = CRGB::Red;
  Serial.println("Step 6: Set LED 0 to Red");
  leds[1] = CRGB::Green;
  Serial.println("Step 7: Set LED 1 to Green");
  leds[2] = CRGB::Blue;
  Serial.println("Step 8: Set LED 2 to Blue");

  Serial.println("Step 9: About to call FastLED.show()...");
  FastLED.show();
  Serial.println("Step 10: FastLED.show() completed - LEDs should be lit!");
  delay(2000);

  FastLED.clear();
  FastLED.show();
  Serial.println("Cleared LEDs");

  // Initialize random number generator
  randomSeed(analogRead(0));
  memset(imgData, 0, sizeof(imgData));
  fxVars[backImgIdx][0] = 1;
  Serial.println("Effect variables initialized");

  StickCP2.Display.println("Ready!");
  Serial.println("=== Setup Complete ===\n");
}

void loop() {
  StickCP2.update();

  // Run effects at ~60 FPS (no timer interrupts)
  callback();
  delay(16);  // ~60 FPS
}

// Debug frame counter
static unsigned long frameCount = 0;
static unsigned long lastDebugTime = 0;

// Main rendering callback (called at 60 Hz)
void callback() {
  frameCount++;

  // Debug output every 60 frames (once per second)
  if (frameCount % 60 == 0) {
    unsigned long now = millis();
    Serial.printf("Frame %lu | FPS: %.1f | Effect: %d | tCounter: %d\n",
                  frameCount,
                  60000.0 / (now - lastDebugTime),
                  fxIdx[backImgIdx],
                  tCounter);
    lastDebugTime = now;
  }

  byte frontImgIdx = 1 - backImgIdx,
       *backPtr    = &imgData[backImgIdx][0],
       r, g, b;
  int  i;

  // Always render back image
  (*renderEffect[fxIdx[backImgIdx]])(backImgIdx);

  // Front render and composite during transitions
  if(tCounter > 0) {
    byte *frontPtr = &imgData[frontImgIdx][0];
    int  alpha, inv;

    (*renderEffect[fxIdx[frontImgIdx]])(frontImgIdx);
    (*renderAlpha[fxIdx[2]])();

    // Composite front over back
    for(i=0; i<NUM_LEDS; i++) {
      alpha = alphaMask[i] + 1;
      inv   = 257 - alpha;
      r = applyGamma((*frontPtr++ * alpha + *backPtr++ * inv) >> 8);
      g = applyGamma((*frontPtr++ * alpha + *backPtr++ * inv) >> 8);
      b = applyGamma((*frontPtr++ * alpha + *backPtr++ * inv) >> 8);
      leds[i] = CRGB(r, g, b);
    }
  } else {
    // No transition; just show back image
    for(i=0; i<NUM_LEDS; i++) {
      r = applyGamma(*backPtr++);
      g = applyGamma(*backPtr++);
      b = applyGamma(*backPtr++);
      leds[i] = CRGB(r, g, b);
    }
  }

  // Debug: show first LED color every 60 frames
  if (frameCount % 60 == 0) {
    Serial.printf("  LED[0] RGB: (%d, %d, %d)\n", leds[0].r, leds[0].g, leds[0].b);
  }

  // Update the LED strip
  FastLED.show();

  // Transition timing
  tCounter++;
  if(tCounter == 0) {
    fxIdx[frontImgIdx] = random(sizeof(renderEffect) / sizeof(renderEffect[0]));
    fxIdx[2]           = random(sizeof(renderAlpha)  / sizeof(renderAlpha[0]));
    transitionTime     = random(30, 181);
    Serial.printf("New transition: Effect %d -> %d, Alpha %d, Duration %d frames\n",
                  fxIdx[backImgIdx], fxIdx[frontImgIdx], fxIdx[2], transitionTime);
    fxVars[frontImgIdx][0] = 0;
    fxVars[2][0]           = 0;
  } else if(tCounter >= transitionTime) {
    fxIdx[backImgIdx] = fxIdx[frontImgIdx];
    backImgIdx        = 1 - backImgIdx;
    tCounter          = -120 - random(240);
  }
}

// ---------------------------------------------------------------------------
// Effect rendering functions
// ---------------------------------------------------------------------------

// Effect 00: Solid color
void renderEffect00(byte idx) {
  if(fxVars[idx][0] == 0) {
    byte *ptr = &imgData[idx][0],
      r = random(256), g = random(256), b = random(256);
    for(int i=0; i<NUM_LEDS; i++) {
      *ptr++ = r; *ptr++ = g; *ptr++ = b;
    }
    fxVars[idx][0] = 1;
  }
}

// Effect 01: Rainbow
void renderEffect01(byte idx) {
  if(fxVars[idx][0] == 0) {
    fxVars[idx][1] = (1 + random(4 * ((NUM_LEDS + 31) / 32))) * 1536;
    fxVars[idx][2] = 4 + random(fxVars[idx][1]) / NUM_LEDS;
    if(random(2) == 0) fxVars[idx][1] = -fxVars[idx][1];
    if(random(2) == 0) fxVars[idx][2] = -fxVars[idx][2];
    fxVars[idx][3] = 0;
    fxVars[idx][0] = 1;
  }

  byte *ptr = &imgData[idx][0];
  long color, i;
  for(i=0; i<NUM_LEDS; i++) {
    color = hsv2rgb(fxVars[idx][3] + fxVars[idx][1] * i / NUM_LEDS, 255, 255);
    *ptr++ = color >> 16; *ptr++ = color >> 8; *ptr++ = color;
  }
  fxVars[idx][3] += fxVars[idx][2];
}

// Effect 02: Sine wave chase
void renderEffect02(byte idx) {
  if(fxVars[idx][0] == 0) {
    fxVars[idx][1] = random(1536);
    fxVars[idx][2] = (1 + random(4 * ((NUM_LEDS + 31) / 32))) * 720;
    fxVars[idx][3] = 4 + random(fxVars[idx][1]) / NUM_LEDS;
    if(random(2) == 0) fxVars[idx][3] = -fxVars[idx][3];
    fxVars[idx][4] = 0;
    fxVars[idx][0] = 1;
  }

  byte *ptr = &imgData[idx][0];
  int  foo;
  long color, i;
  for(long i=0; i<NUM_LEDS; i++) {
    foo = fixSin(fxVars[idx][4] + fxVars[idx][2] * i / NUM_LEDS);
    color = (foo >= 0) ?
       hsv2rgb(fxVars[idx][1], 254 - (foo * 2), 255) :
       hsv2rgb(fxVars[idx][1], 255, 254 + foo * 2);
    *ptr++ = color >> 16; *ptr++ = color >> 8; *ptr++ = color;
  }
  fxVars[idx][4] += fxVars[idx][3];
}

// Flag pattern data
#define C_RED   160,   0,   0
#define C_WHITE 255, 255, 255
#define C_BLUE    0,   0, 100
const byte flagTable[]  = {
  C_BLUE , C_WHITE, C_BLUE , C_WHITE, C_BLUE , C_WHITE, C_BLUE,
  C_RED  , C_WHITE, C_RED  , C_WHITE, C_RED  , C_WHITE, C_RED ,
  C_WHITE, C_RED  , C_WHITE, C_RED  , C_WHITE, C_RED };

// Effect 03: Wavy flag
void renderEffect03(byte idx) {
  long i, sum, s, x;
  int  idx1, idx2, a, b;
  if(fxVars[idx][0] == 0) {
    fxVars[idx][1] = 720 + random(720);
    fxVars[idx][2] = 4 + random(10);
    fxVars[idx][3] = 200 + random(200);
    fxVars[idx][4] = 0;
    fxVars[idx][0] = 1;
  }
  for(sum=0, i=0; i<NUM_LEDS-1; i++) {
    sum += fxVars[idx][3] + fixCos(fxVars[idx][4] + fxVars[idx][1] *
      i / NUM_LEDS);
  }

  byte *ptr = &imgData[idx][0];
  for(s=0, i=0; i<NUM_LEDS; i++) {
    x = 256L * ((sizeof(flagTable) / 3) - 1) * s / sum;
    idx1 =  (x >> 8)      * 3;
    idx2 = ((x >> 8) + 1) * 3;
    b    = (x & 255) + 1;
    a    = 257 - b;
    *ptr++ = ((flagTable[idx1    ] * a) + (flagTable[idx2    ] * b)) >> 8;
    *ptr++ = ((flagTable[idx1 + 1] * a) + (flagTable[idx2 + 1] * b)) >> 8;
    *ptr++ = ((flagTable[idx1 + 2] * a) + (flagTable[idx2 + 2] * b)) >> 8;
    s += fxVars[idx][3] + fixCos(fxVars[idx][4] + fxVars[idx][1] *
      i / NUM_LEDS);
  }

  fxVars[idx][4] += fxVars[idx][2];
  if(fxVars[idx][4] >= 720) fxVars[idx][4] -= 720;
}

// ---------------------------------------------------------------------------
// Alpha/transition rendering functions
// ---------------------------------------------------------------------------

// Alpha 00: Simple fade
void renderAlpha00(void) {
  byte fade = 255L * tCounter / transitionTime;
  for(int i=0; i<NUM_LEDS; i++) alphaMask[i] = fade;
}

// Alpha 01: Wipe left or right
void renderAlpha01(void) {
  long x, y, b;
  if(fxVars[2][0] == 0) {
    fxVars[2][1] = random(1, NUM_LEDS);
    fxVars[2][2] = (random(2) == 0) ? 255 : -255;
    fxVars[2][0] = 1;
  }

  b = (fxVars[2][2] > 0) ?
    (255L + (NUM_LEDS * fxVars[2][2] / fxVars[2][1])) *
      tCounter / transitionTime - (NUM_LEDS * fxVars[2][2] / fxVars[2][1]) :
    (255L - (NUM_LEDS * fxVars[2][2] / fxVars[2][1])) *
      tCounter / transitionTime;
  for(x=0; x<NUM_LEDS; x++) {
    y = x * fxVars[2][2] / fxVars[2][1] + b;
    if(y < 0)         alphaMask[x] = 0;
    else if(y >= 255) alphaMask[x] = 255;
    else              alphaMask[x] = (byte)y;
  }
}

// Alpha 02: Dither reveal
void renderAlpha02(void) {
  long fade;
  int  i, bit, reverse, hiWord;

  if(fxVars[2][0] == 0) {
    int hiBit, n = (NUM_LEDS - 1) >> 1;
    for(hiBit=1; n; n >>=1) hiBit <<= 1;
    fxVars[2][1] = hiBit;
    fxVars[2][0] = 1;
  }

  for(i=0; i<NUM_LEDS; i++) {
    for(reverse=0, bit=1; bit <= fxVars[2][1]; bit <<= 1) {
      reverse <<= 1;
      if(i & bit) reverse |= 1;
    }
    fade   = 256L * NUM_LEDS * tCounter / transitionTime;
    hiWord = (fade >> 8);
    if(reverse == hiWord)     alphaMask[i] = (fade & 255);
    else if(reverse < hiWord) alphaMask[i] = 255;
    else                      alphaMask[i] = 0;
  }
}

// ---------------------------------------------------------------------------
// Color and math utility functions
// ---------------------------------------------------------------------------

// HSV to RGB conversion
long hsv2rgb(long h, byte s, byte v) {
  byte r, g, b, lo;
  int  s1;
  long v1;

  h %= 1536;
  if(h < 0) h += 1536;
  lo = h & 255;
  switch(h >> 8) {
    case 0 : r = 255     ; g =  lo     ; b =   0     ; break;
    case 1 : r = 255 - lo; g = 255     ; b =   0     ; break;
    case 2 : r =   0     ; g = 255     ; b =  lo     ; break;
    case 3 : r =   0     ; g = 255 - lo; b = 255     ; break;
    case 4 : r =  lo     ; g =   0     ; b = 255     ; break;
    default: r = 255     ; g =   0     ; b = 255 - lo; break;
  }

  s1 = s + 1;
  r = 255 - (((255 - r) * s1) >> 8);
  g = 255 - (((255 - g) * s1) >> 8);
  b = 255 - (((255 - b) * s1) >> 8);

  v1 = v + 1;
  return (((r * v1) & 0xff00) << 8) |
          ((g * v1) & 0xff00)       |
         ( (b * v1)           >> 8);
}

// Gamma correction table for WS2812B (8-bit output, 0-255)
// Adapted from original LPD8806 table - creates rich colors and dramatic dark gaps
const byte gammaTable[256] = {
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  2,  2,
    3,  3,  4,  4,  4,  4,  5,  5,  5,  5,  6,  6,  6,  7,  7,  7,
    8,  8,  8,  9,  9,  9, 10, 10, 11, 11, 11, 12, 12, 13, 13, 14,
   14, 15, 15, 16, 16, 17, 17, 18, 18, 19, 19, 20, 20, 21, 22, 22,
   23, 23, 24, 25, 25, 26, 26, 27, 28, 28, 29, 30, 30, 31, 32, 33,
   33, 34, 35, 35, 36, 37, 38, 38, 39, 40, 41, 42, 42, 43, 44, 45,
   46, 47, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 56, 57, 58, 59,
   60, 61, 62, 63, 64, 65, 66, 67, 68, 70, 71, 72, 73, 74, 75, 76,
   77, 78, 79, 81, 82, 83, 84, 85, 86, 88, 89, 90, 91, 92, 94, 95,
   96, 97, 99,100,101,102,104,105,106,108,109,110,112,113,114,116,
  117,119,120,121,123,124,126,127,129,130,132,133,135,136,138,139,
  141,142,144,145,147,149,150,152,153,155,157,158,160,162,163,165,
  167,168,170,172,174,175,177,179,181,182,184,186,188,190,192,193,
  195,197,199,201,203,205,207,209,211,213,215,217,219,221,223,225
};

inline byte applyGamma(byte x) {
  return gammaTable[x];
}

// Sine table for smooth animations
const signed char sineTable[181]  = {
    0,  1,  2,  3,  5,  6,  7,  8,  9, 10, 11, 12, 13, 15, 16, 17,
   18, 19, 20, 21, 22, 23, 24, 25, 27, 28, 29, 30, 31, 32, 33, 34,
   35, 36, 37, 38, 39, 40, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51,
   52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67,
   67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 77, 78, 79, 80, 81,
   82, 83, 83, 84, 85, 86, 87, 88, 88, 89, 90, 91, 92, 92, 93, 94,
   95, 95, 96, 97, 97, 98, 99,100,100,101,102,102,103,104,104,105,
  105,106,107,107,108,108,109,110,110,111,111,112,112,113,113,114,
  114,115,115,116,116,117,117,117,118,118,119,119,120,120,120,121,
  121,121,122,122,122,123,123,123,123,124,124,124,124,125,125,125,
  125,125,126,126,126,126,126,126,126,127,127,127,127,127,127,127,
  127,127,127,127,127
};

signed char fixSin(int angle) {
  angle %= 720;
  if(angle < 0) angle += 720;
  return (angle <= 360) ?
     sineTable[(angle <= 180) ?
       angle          :
      (360 - angle)] :
    -sineTable[(angle <= 540) ?
      (angle - 360)   :
      (720 - angle)] ;
}

signed char fixCos(int angle) {
  angle %= 720;
  if(angle < 0) angle += 720;
  return (angle <= 360) ?
    ((angle <= 180) ?  sineTable[180 - angle]  :
                      -sineTable[angle - 180]) :
    ((angle <= 540) ? -sineTable[540 - angle]  :
                       sineTable[angle - 540]) ;
}
