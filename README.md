# Day/Night Cycle Animation

An autonomous ambient display featuring a scenic day/night cycle animation for the Waveshare ESP32-S3-Touch-LCD-4.3B.

## Features

- **Complete day/night cycle** - Full transition over 2 minutes (configurable)
- **Sun animation** - Golden sun with orange glow rising and setting in a smooth parabolic arc
- **Moon with crescent** - Cream-colored moon with lavender glow and proper crescent shape
- **Twinkling stars** - 50 stars that fade in at night with randomized twinkle effects
- **Layered mountains** - 3 mountain layers with atmospheric depth and time-based coloring
- **Animated river** - Gentle ripple animation with sun/moonlight sparkle reflections
- **Smooth transitions** - Gradual color changes across 4 sky palettes (dawn, day, dusk, night)

## Hardware Requirements

**Waveshare ESP32-S3-Touch-LCD-4.3B**
- Product page: https://www.waveshare.com/esp32-s3-touch-lcd-4.3b.htm
- Display: 800x480 RGB LCD
- Processor: ESP32-S3
- Touch: GT911 capacitive touch controller
- Memory: 8MB PSRAM (required for framebuffer)

## Day/Night Cycle Timeline

| Phase | Time Range | Description |
|-------|------------|-------------|
| Dawn | 0.00 - 0.15 | Night sky transitions to coral sunrise, sun rises from left |
| Day | 0.15 - 0.45 | Bright blue sky, sun traverses overhead |
| Dusk | 0.45 - 0.60 | Sky turns purple/orange, sun sets on right |
| Night | 0.60 - 1.00 | Dark sky with stars and moon, silver river sparkles |

## Installation

### Prerequisites

1. **Arduino IDE** (2.0 or later recommended)
2. **ESP32 Board Package** - Add Espressif ESP32 boards via Board Manager
3. **Required Libraries**:
   - `ESP32_Display_Panel` - Espressif display panel driver
   - `LVGL` (v8.x) - Light and Versatile Graphics Library

### Setup

1. Clone or download this project
2. Open `ws-4.3-daynight.ino` in Arduino IDE
3. Select board: **ESP32S3 Dev Module**
4. Configure board settings:
   - PSRAM: **OPI PSRAM**
   - Flash Mode: **QIO 80MHz**
   - USB CDC On Boot: **Enabled** (for Serial output)
5. Connect the Waveshare display via USB-C
6. Upload the sketch

## Project Files

| File | Description |
|------|-------------|
| `ws-4.3-daynight.ino` | Main Arduino sketch - board/LVGL initialization |
| `daynight.h` | Scene rendering logic - all drawing and animation code |
| `lvgl_v8_port.h/cpp` | LVGL v8 porting layer for ESP32 display panel |
| `esp_panel_board_custom_conf.h` | Board-specific configuration |

## Configuration

All configuration constants are in the `DayNightConfig` namespace in `daynight.h`:

### Timing
```cpp
CYCLE_DURATION = 120.0f    // Full cycle in seconds (default: 2 minutes)
UPDATE_INTERVAL_MS = 33    // Frame interval (~30 FPS)
```

### Celestial Bodies
```cpp
SUN_RADIUS = 35            // Sun size in pixels
MOON_RADIUS = 28           // Moon size in pixels
ARC_HEIGHT = 200           // Height of sun/moon arc path
NUM_STARS = 50             // Number of twinkling stars
```

### River Animation
```cpp
RIPPLE_SPEED = 0.05f       // Ripple animation speed
RIPPLE_AMPLITUDE = 2.0f    // Ripple wave height
```

### Color Palettes

**Sky Colors** (can be customized for different moods):
```cpp
// Dawn
DAWN_SKY_TOP = 0x1A1A3D     // Deep blue-purple
DAWN_SKY_BOTTOM = 0xFF7F50  // Coral orange

// Day
DAY_SKY_TOP = 0x4A90D9      // Bright blue
DAY_SKY_BOTTOM = 0x87CEEB   // Light sky blue

// Dusk
DUSK_SKY_TOP = 0x2C1654     // Deep purple
DUSK_SKY_BOTTOM = 0xFF6347  // Tomato red/orange

// Night
NIGHT_SKY_TOP = 0x0A0A1A    // Nearly black
NIGHT_SKY_BOTTOM = 0x1A1A3D // Dark blue
```

## Architecture

### Rendering Pipeline

Each frame is rendered in this order:
1. **Sky gradient** - Vertical gradient from top to bottom colors
2. **Stars** - Drawn over sky (visible only at night with fade in/out)
3. **Sun/Moon** - Celestial body with glow effect
4. **Mountains** - 3 layers from far to near with time-based colors
5. **River** - Ripple animation with sparkle reflections
6. **Ground** - Simple dark brown strip

### Technical Details

- **Direct pixel manipulation** - Uses LVGL canvas buffer for per-pixel control
- **PSRAM allocation** - ~768KB framebuffer (800x480x2 bytes)
- **Timer-based animation** - LVGL timer callback at 30 FPS
- **Color interpolation** - Smooth blending between palette colors
- **No touch interaction** - Autonomous ambient display

### Memory Usage

```
Framebuffer: 768,000 bytes (PSRAM)
Star data: ~600 bytes
Mountain peaks: ~112 bytes
Total PSRAM: ~769 KB
```

## Customization Ideas

- Adjust `CYCLE_DURATION` for longer/shorter day cycles
- Modify color palettes for different moods (warmer/cooler)
- Change `NUM_STARS` for denser/sparser night sky
- Edit mountain peak coordinates in `generateMountains()` for different silhouettes
- Adjust sparkle intensity by modifying the river sparkle thresholds

## License

MIT License - Feel free to use and modify for your projects.
