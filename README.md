# LED Pattern Effects for M5Stack Stick C Plus 2

Ported LED headband effects to M5Stack Stick C Plus 2 with 100 WS2812B LEDs.

## Hardware

- **Controller**: M5Stack Stick C Plus 2 (ESP32-based)
- **LEDs**: 100x WS2812B addressable RGB LEDs
- **Data Pin**: GPIO 32
- **Power**: External power recommended for full brightness

## Features

### Effects
1. **Solid Colors** - Random vibrant solid colors
2. **Rainbow** - Smooth rotating color wheel with variable speed
3. **Sine Wave Chase** - Color waves with dramatic dark gaps
4. **Wavy Flag** - Animated red/white/blue patriotic pattern

### Transitions
- Simple fade
- Left/right wipe
- Dither reveal

### Technical Highlights
- 60 FPS smooth animation
- Gamma correction for rich, saturated colors
- Double-buffered rendering with alpha compositing
- Parametric effect generation with randomization
- Fixed signed/unsigned char bug for proper dark gaps

## Installation

### Required Libraries
Install via Arduino Library Manager:
- `M5StickCPlus2` by M5Stack
- `FastLED` by Daniel Garcia

### Board Setup
1. Install M5Stack board support:
   - Add to Board Manager URLs: `https://m5stack.oss-cn-shenzhen.aliyuncs.com/resource/arduino/package_m5stack_index.json`
   - Install "M5Stack by M5Stack official"
2. Select board: **M5Stick-C-Plus2**

### Upload with Arduino CLI
```bash
arduino-cli compile --fqbn m5stack:esp32:m5stack_stickc_plus2 larry_test_m5stack.ino
arduino-cli upload -p /dev/cu.usbserial-XXXXX --fqbn m5stack:esp32:m5stack_stickc_plus2 larry_test_m5stack
```

## Configuration

Adjust these defines in `larry_test_m5stack.ino`:

```cpp
#define LED_PIN     32       // GPIO pin for LED data
#define NUM_LEDS    100      // Number of LEDs in strip
#define BRIGHTNESS  96       // Global brightness (0-255)
#define COLOR_ORDER GRB      // May need RGB depending on strip
```

## Troubleshooting

### No LEDs lighting up
- Check GPIO 32 connection
- Verify external power supply
- Try reducing `NUM_LEDS` and `BRIGHTNESS`

### Colors look washed out
- Gamma correction is applied automatically
- Increase `BRIGHTNESS` if too dim

### No dark gaps in patterns
- Ensure using the fixed version with `signed char` for sine functions
- ESP32 uses unsigned `char` by default, which breaks the sine wave troughs

## Credits

Original LPD8806 headband code adapted for WS2812B LEDs on ESP32.

Key fixes:
- Removed timer interrupt conflicts
- Added 8-bit gamma correction table
- Fixed signed/unsigned char bug for proper dark gaps
