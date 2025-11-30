/**
 * @file daynight.h
 * @brief Day/Night Cycle Scenic Animation for ESP32-S3 with LVGL v8
 *
 * Features:
 * - Smooth day/night cycle over 2 minutes
 * - Sun rising and setting in parabolic arc
 * - Moon with soft glow and twinkling stars
 * - Layered mountains with atmospheric depth
 * - River with gentle ripple animation reflecting sky colors
 * - Autonomous ambient display (no touch interaction)
 */

#ifndef DAYNIGHT_H
#define DAYNIGHT_H

#include <Arduino.h>
#include <lvgl.h>
#include <esp_heap_caps.h>
#include <math.h>

// ============================================================================
// Configuration Constants
// ============================================================================
namespace DayNightConfig {
    // Screen dimensions
    static constexpr int SCREEN_WIDTH = 800;
    static constexpr int SCREEN_HEIGHT = 480;

    // Layout
    static constexpr int HORIZON_Y = 280;          // Where sky meets mountains
    static constexpr int RIVER_TOP = 340;          // River starts here
    static constexpr int RIVER_BOTTOM = 400;       // River ends here
    static constexpr int GROUND_Y = 400;           // Ground starts here

    // Animation timing
    static constexpr float CYCLE_DURATION = 120.0f;   // 2 minutes for full cycle
    static constexpr int UPDATE_INTERVAL_MS = 33;      // ~30 FPS
    static constexpr float TIME_INCREMENT = 1.0f / (CYCLE_DURATION * 30.0f);

    // Celestial bodies
    static constexpr int SUN_RADIUS = 35;
    static constexpr int SUN_GLOW_RADIUS = 55;
    static constexpr int MOON_RADIUS = 28;
    static constexpr int MOON_GLOW_RADIUS = 40;
    static constexpr int ARC_HEIGHT = 200;         // Height of sun/moon arc

    // Stars
    static constexpr int NUM_STARS = 50;
    static constexpr float TWINKLE_SPEED = 0.08f;

    // River ripples
    static constexpr float RIPPLE_SPEED = 0.05f;
    static constexpr float RIPPLE_AMPLITUDE = 2.0f;

    // ========== COLOR PALETTES ==========

    // Dawn sky (time 0.00 - 0.15)
    static constexpr uint32_t DAWN_SKY_TOP = 0x1A1A3D;       // Deep blue-purple
    static constexpr uint32_t DAWN_SKY_BOTTOM = 0xFF7F50;    // Coral orange

    // Day sky (time 0.15 - 0.45)
    static constexpr uint32_t DAY_SKY_TOP = 0x4A90D9;        // Bright blue
    static constexpr uint32_t DAY_SKY_BOTTOM = 0x87CEEB;     // Light sky blue

    // Dusk sky (time 0.45 - 0.60)
    static constexpr uint32_t DUSK_SKY_TOP = 0x2C1654;       // Deep purple
    static constexpr uint32_t DUSK_SKY_BOTTOM = 0xFF6347;    // Tomato red/orange

    // Night sky (time 0.60 - 1.00)
    static constexpr uint32_t NIGHT_SKY_TOP = 0x0A0A1A;      // Nearly black
    static constexpr uint32_t NIGHT_SKY_BOTTOM = 0x1A1A3D;   // Dark blue

    // Celestial bodies
    static constexpr uint32_t SUN_COLOR = 0xFFD700;          // Golden yellow
    static constexpr uint32_t SUN_GLOW_COLOR = 0xFFA500;     // Orange glow
    static constexpr uint32_t MOON_COLOR = 0xF5F5DC;         // Beige/cream
    static constexpr uint32_t MOON_GLOW_COLOR = 0xE6E6FA;    // Lavender
    static constexpr uint32_t STAR_COLOR = 0xFFFFFF;         // White

    // Mountains - Day
    static constexpr uint32_t MTN_FAR_DAY = 0xB8A9C9;        // Light purple
    static constexpr uint32_t MTN_MID_DAY = 0x8B7BA8;        // Medium purple
    static constexpr uint32_t MTN_NEAR_DAY = 0x5D4E75;       // Dark purple

    // Mountains - Dusk
    static constexpr uint32_t MTN_FAR_DUSK = 0xD4A574;       // Golden tan
    static constexpr uint32_t MTN_MID_DUSK = 0xA67B5B;       // Bronze
    static constexpr uint32_t MTN_NEAR_DUSK = 0x6B4423;      // Dark sienna

    // Mountains - Night
    static constexpr uint32_t MTN_FAR_NIGHT = 0x2A2A4A;      // Dark blue-gray
    static constexpr uint32_t MTN_MID_NIGHT = 0x1A1A3A;      // Darker
    static constexpr uint32_t MTN_NEAR_NIGHT = 0x0F0F2A;     // Nearly black

    // River & Ground
    static constexpr uint32_t GROUND_COLOR = 0x2D1F14;       // Dark brown
    static constexpr uint32_t RIVER_HIGHLIGHT = 0xFFFFFF;    // White sparkle
}

// ============================================================================
// Star Structure
// ============================================================================
struct Star {
    int x, y;
    float brightness;        // 0.0 to 1.0
    float twinkle_phase;
    float twinkle_speed;
    int size;                // 1-3 pixels
};

// ============================================================================
// DayNight Class
// ============================================================================
class DayNight {
private:
    // LVGL objects
    lv_obj_t* canvas;
    lv_color_t* canvas_buffer;

    // Animation timer
    lv_timer_t* animation_timer;

    // Time state
    float day_time;          // 0.0 to 1.0 (full cycle)
    float ripple_phase;      // River ripple animation

    // Stars
    Star stars[DayNightConfig::NUM_STARS];

    // Pre-generated mountain peaks (x, y pairs)
    int mtn_peaks_far[20];   // 10 peaks
    int mtn_peaks_mid[18];   // 9 peaks
    int mtn_peaks_near[18];  // 9 peaks

    // ========================================================================
    // Color Utilities
    // ========================================================================

    // Extract RGB components from 24-bit color
    void extractRGB(uint32_t color, int& r, int& g, int& b) {
        r = (color >> 16) & 0xFF;
        g = (color >> 8) & 0xFF;
        b = color & 0xFF;
    }

    // Interpolate between two colors
    lv_color_t interpolateColor(uint32_t c1, uint32_t c2, float t) {
        int r1, g1, b1, r2, g2, b2;
        extractRGB(c1, r1, g1, b1);
        extractRGB(c2, r2, g2, b2);

        uint8_t r = r1 + (int)((r2 - r1) * t);
        uint8_t g = g1 + (int)((g2 - g1) * t);
        uint8_t b = b1 + (int)((b2 - b1) * t);

        return lv_color_make(r, g, b);
    }

    // Get sky colors based on time of day
    void getSkyColors(uint32_t& top, uint32_t& bottom) {
        if (day_time < 0.15f) {
            // Dawn: 0.00 - 0.15
            float t = day_time / 0.15f;
            top = blendColors(DayNightConfig::NIGHT_SKY_TOP, DayNightConfig::DAWN_SKY_TOP, t);
            bottom = blendColors(DayNightConfig::NIGHT_SKY_BOTTOM, DayNightConfig::DAWN_SKY_BOTTOM, t);
        }
        else if (day_time < 0.25f) {
            // Dawn to Day: 0.15 - 0.25
            float t = (day_time - 0.15f) / 0.10f;
            top = blendColors(DayNightConfig::DAWN_SKY_TOP, DayNightConfig::DAY_SKY_TOP, t);
            bottom = blendColors(DayNightConfig::DAWN_SKY_BOTTOM, DayNightConfig::DAY_SKY_BOTTOM, t);
        }
        else if (day_time < 0.45f) {
            // Day: 0.25 - 0.45
            top = DayNightConfig::DAY_SKY_TOP;
            bottom = DayNightConfig::DAY_SKY_BOTTOM;
        }
        else if (day_time < 0.55f) {
            // Day to Dusk: 0.45 - 0.55
            float t = (day_time - 0.45f) / 0.10f;
            top = blendColors(DayNightConfig::DAY_SKY_TOP, DayNightConfig::DUSK_SKY_TOP, t);
            bottom = blendColors(DayNightConfig::DAY_SKY_BOTTOM, DayNightConfig::DUSK_SKY_BOTTOM, t);
        }
        else if (day_time < 0.65f) {
            // Dusk to Night: 0.55 - 0.65
            float t = (day_time - 0.55f) / 0.10f;
            top = blendColors(DayNightConfig::DUSK_SKY_TOP, DayNightConfig::NIGHT_SKY_TOP, t);
            bottom = blendColors(DayNightConfig::DUSK_SKY_BOTTOM, DayNightConfig::NIGHT_SKY_BOTTOM, t);
        }
        else {
            // Night: 0.65 - 1.00
            top = DayNightConfig::NIGHT_SKY_TOP;
            bottom = DayNightConfig::NIGHT_SKY_BOTTOM;
        }
    }

    uint32_t blendColors(uint32_t c1, uint32_t c2, float t) {
        int r1, g1, b1, r2, g2, b2;
        extractRGB(c1, r1, g1, b1);
        extractRGB(c2, r2, g2, b2);

        int r = r1 + (int)((r2 - r1) * t);
        int g = g1 + (int)((g2 - g1) * t);
        int b = b1 + (int)((b2 - b1) * t);

        return ((r & 0xFF) << 16) | ((g & 0xFF) << 8) | (b & 0xFF);
    }

    // Get mountain colors based on time of day
    void getMountainColors(uint32_t& far_c, uint32_t& mid_c, uint32_t& near_c) {
        if (day_time < 0.20f) {
            // Night to Dawn
            float t = day_time / 0.20f;
            far_c = blendColors(DayNightConfig::MTN_FAR_NIGHT, DayNightConfig::MTN_FAR_DAY, t);
            mid_c = blendColors(DayNightConfig::MTN_MID_NIGHT, DayNightConfig::MTN_MID_DAY, t);
            near_c = blendColors(DayNightConfig::MTN_NEAR_NIGHT, DayNightConfig::MTN_NEAR_DAY, t);
        }
        else if (day_time < 0.45f) {
            // Day
            far_c = DayNightConfig::MTN_FAR_DAY;
            mid_c = DayNightConfig::MTN_MID_DAY;
            near_c = DayNightConfig::MTN_NEAR_DAY;
        }
        else if (day_time < 0.55f) {
            // Day to Dusk
            float t = (day_time - 0.45f) / 0.10f;
            far_c = blendColors(DayNightConfig::MTN_FAR_DAY, DayNightConfig::MTN_FAR_DUSK, t);
            mid_c = blendColors(DayNightConfig::MTN_MID_DAY, DayNightConfig::MTN_MID_DUSK, t);
            near_c = blendColors(DayNightConfig::MTN_NEAR_DAY, DayNightConfig::MTN_NEAR_DUSK, t);
        }
        else if (day_time < 0.65f) {
            // Dusk to Night
            float t = (day_time - 0.55f) / 0.10f;
            far_c = blendColors(DayNightConfig::MTN_FAR_DUSK, DayNightConfig::MTN_FAR_NIGHT, t);
            mid_c = blendColors(DayNightConfig::MTN_MID_DUSK, DayNightConfig::MTN_MID_NIGHT, t);
            near_c = blendColors(DayNightConfig::MTN_NEAR_DUSK, DayNightConfig::MTN_NEAR_NIGHT, t);
        }
        else {
            // Night
            far_c = DayNightConfig::MTN_FAR_NIGHT;
            mid_c = DayNightConfig::MTN_MID_NIGHT;
            near_c = DayNightConfig::MTN_NEAR_NIGHT;
        }
    }

    // ========================================================================
    // Initialization
    // ========================================================================

    void generateStars() {
        for (int i = 0; i < DayNightConfig::NUM_STARS; i++) {
            // Stars only in upper portion of sky (above mountains)
            stars[i].x = random(DayNightConfig::SCREEN_WIDTH);
            stars[i].y = random(DayNightConfig::HORIZON_Y - 50);
            stars[i].brightness = 0.5f + (random(50) / 100.0f);
            stars[i].twinkle_phase = random(628) / 100.0f;  // 0 to 2*PI
            stars[i].twinkle_speed = DayNightConfig::TWINKLE_SPEED * (0.5f + random(100) / 100.0f);
            stars[i].size = 1 + random(3);  // 1-3 pixels
        }
    }

    void generateMountains() {
        // Far mountains (gentle rolling hills)
        int far_x[] = {0, 80, 150, 250, 350, 450, 550, 650, 750, 800};
        int far_y[] = {220, 180, 200, 160, 190, 170, 195, 175, 205, 220};
        for (int i = 0; i < 10; i++) {
            mtn_peaks_far[i * 2] = far_x[i];
            mtn_peaks_far[i * 2 + 1] = far_y[i];
        }

        // Mid mountains (Mt. Fuji style prominent peak)
        int mid_x[] = {0, 100, 200, 300, 400, 500, 600, 700, 800};
        int mid_y[] = {280, 240, 270, 220, 130, 220, 260, 230, 280};
        for (int i = 0; i < 9; i++) {
            mtn_peaks_mid[i * 2] = mid_x[i];
            mtn_peaks_mid[i * 2 + 1] = mid_y[i];
        }

        // Near mountains (dark silhouettes)
        int near_x[] = {0, 100, 200, 300, 400, 500, 600, 700, 800};
        int near_y[] = {340, 300, 330, 310, 320, 300, 325, 305, 340};
        for (int i = 0; i < 9; i++) {
            mtn_peaks_near[i * 2] = near_x[i];
            mtn_peaks_near[i * 2 + 1] = near_y[i];
        }
    }

    // ========================================================================
    // Drawing Functions
    // ========================================================================

    void drawFilledCircle(int cx, int cy, int radius, lv_color_t color) {
        for (int dy = -radius; dy <= radius; dy++) {
            for (int dx = -radius; dx <= radius; dx++) {
                if (dx * dx + dy * dy <= radius * radius) {
                    int px = cx + dx;
                    int py = cy + dy;
                    if (px >= 0 && px < DayNightConfig::SCREEN_WIDTH &&
                        py >= 0 && py < DayNightConfig::SCREEN_HEIGHT) {
                        canvas_buffer[py * DayNightConfig::SCREEN_WIDTH + px] = color;
                    }
                }
            }
        }
    }

    void drawSkyGradient() {
        uint32_t top_color, bottom_color;
        getSkyColors(top_color, bottom_color);

        int r1, g1, b1, r2, g2, b2;
        extractRGB(top_color, r1, g1, b1);
        extractRGB(bottom_color, r2, g2, b2);

        // Draw gradient from top to horizon
        for (int y = 0; y < DayNightConfig::RIVER_TOP; y++) {
            float t = (float)y / DayNightConfig::RIVER_TOP;
            uint8_t r = r1 + (int)((r2 - r1) * t);
            uint8_t g = g1 + (int)((g2 - g1) * t);
            uint8_t b = b1 + (int)((b2 - b1) * t);
            lv_color_t color = lv_color_make(r, g, b);

            for (int x = 0; x < DayNightConfig::SCREEN_WIDTH; x++) {
                canvas_buffer[y * DayNightConfig::SCREEN_WIDTH + x] = color;
            }
        }
    }

    void drawStars() {
        // Stars only visible at night (time 0.60 - 1.00 and 0.00 - 0.10)
        float star_visibility = 0.0f;

        if (day_time >= 0.60f) {
            // Fade in during dusk->night transition
            star_visibility = min(1.0f, (day_time - 0.60f) / 0.10f);
        }
        else if (day_time <= 0.10f) {
            // Fade out during night->dawn transition
            star_visibility = max(0.0f, 1.0f - (day_time / 0.10f));
        }

        if (star_visibility <= 0.01f) return;

        for (int i = 0; i < DayNightConfig::NUM_STARS; i++) {
            Star& s = stars[i];

            // Update twinkle
            s.twinkle_phase += s.twinkle_speed;
            if (s.twinkle_phase > 6.28318f) s.twinkle_phase -= 6.28318f;

            // Calculate current brightness with twinkle
            float twinkle = 0.7f + 0.3f * sin(s.twinkle_phase);
            float brightness = s.brightness * twinkle * star_visibility;

            if (brightness < 0.1f) continue;

            // Draw star (1-3 pixel size based on brightness)
            uint8_t gray = (uint8_t)(255 * brightness);
            lv_color_t color = lv_color_make(gray, gray, gray);

            // Draw based on size
            int px = s.x;
            int py = s.y;
            if (px >= 0 && px < DayNightConfig::SCREEN_WIDTH &&
                py >= 0 && py < DayNightConfig::SCREEN_HEIGHT) {
                canvas_buffer[py * DayNightConfig::SCREEN_WIDTH + px] = color;

                // Larger stars have cross pattern
                if (s.size >= 2 && brightness > 0.5f) {
                    if (px > 0) canvas_buffer[py * DayNightConfig::SCREEN_WIDTH + px - 1] = color;
                    if (px < DayNightConfig::SCREEN_WIDTH - 1) canvas_buffer[py * DayNightConfig::SCREEN_WIDTH + px + 1] = color;
                    if (py > 0) canvas_buffer[(py - 1) * DayNightConfig::SCREEN_WIDTH + px] = color;
                    if (py < DayNightConfig::SCREEN_HEIGHT - 1) canvas_buffer[(py + 1) * DayNightConfig::SCREEN_WIDTH + px] = color;
                }
            }
        }
    }

    void drawSun() {
        // Sun visible from 0.05 to 0.55 (rise at dawn, set at dusk)
        if (day_time < 0.05f || day_time > 0.55f) return;

        // Calculate sun position along arc (linear phase from 0 to 1)
        float sun_phase = (day_time - 0.05f) / 0.50f;

        // Parabolic arc
        int sun_x = 50 + (int)(sun_phase * (DayNightConfig::SCREEN_WIDTH - 100));
        int sun_y = DayNightConfig::HORIZON_Y - 30 - (int)(sin(sun_phase * M_PI) * DayNightConfig::ARC_HEIGHT);

        // Draw glow first (larger, semi-transparent)
        lv_color_t glow_color = lv_color_hex(DayNightConfig::SUN_GLOW_COLOR);
        for (int dy = -DayNightConfig::SUN_GLOW_RADIUS; dy <= DayNightConfig::SUN_GLOW_RADIUS; dy++) {
            for (int dx = -DayNightConfig::SUN_GLOW_RADIUS; dx <= DayNightConfig::SUN_GLOW_RADIUS; dx++) {
                int dist_sq = dx * dx + dy * dy;
                if (dist_sq <= DayNightConfig::SUN_GLOW_RADIUS * DayNightConfig::SUN_GLOW_RADIUS &&
                    dist_sq > DayNightConfig::SUN_RADIUS * DayNightConfig::SUN_RADIUS) {
                    int px = sun_x + dx;
                    int py = sun_y + dy;
                    if (px >= 0 && px < DayNightConfig::SCREEN_WIDTH &&
                        py >= 0 && py < DayNightConfig::HORIZON_Y) {
                        canvas_buffer[py * DayNightConfig::SCREEN_WIDTH + px] = glow_color;
                    }
                }
            }
        }

        // Draw sun body
        lv_color_t sun_color = lv_color_hex(DayNightConfig::SUN_COLOR);
        drawFilledCircle(sun_x, sun_y, DayNightConfig::SUN_RADIUS, sun_color);
    }

    void drawMoon() {
        // Moon visible from 0.60 to 1.00 and 0.00 to 0.15
        bool moon_visible = (day_time >= 0.60f || day_time <= 0.15f);
        if (!moon_visible) return;

        // Calculate moon position along arc
        float moon_phase;
        if (day_time >= 0.60f) {
            // Rising: 0.60 to 1.00
            moon_phase = (day_time - 0.60f) / 0.55f;  // 0 to ~0.73
        } else {
            // Setting: 0.00 to 0.15
            moon_phase = (0.40f + day_time) / 0.55f;  // ~0.73 to 1.0
        }

        // Parabolic arc - LEFT to RIGHT (same direction as sun, but at night)
        // This ensures sun sets on RIGHT, moon rises on LEFT (opposite sides)
        int moon_x = 50 + (int)(moon_phase * (DayNightConfig::SCREEN_WIDTH - 100));
        int moon_y = DayNightConfig::HORIZON_Y - 50 - (int)(sin(moon_phase * M_PI) * (DayNightConfig::ARC_HEIGHT - 20));

        // Get current sky colors for proper crescent blending
        uint32_t sky_top, sky_bottom;
        getSkyColors(sky_top, sky_bottom);

        // Calculate sky color at moon's position for natural crescent shadow
        float sky_t = (float)(moon_y) / DayNightConfig::RIVER_TOP;
        sky_t = max(0.0f, min(1.0f, sky_t));
        lv_color_t shadow_color = interpolateColor(sky_top, sky_bottom, sky_t);

        // Draw soft glow
        lv_color_t glow_color = lv_color_hex(DayNightConfig::MOON_GLOW_COLOR);
        for (int dy = -DayNightConfig::MOON_GLOW_RADIUS; dy <= DayNightConfig::MOON_GLOW_RADIUS; dy++) {
            for (int dx = -DayNightConfig::MOON_GLOW_RADIUS; dx <= DayNightConfig::MOON_GLOW_RADIUS; dx++) {
                int dist_sq = dx * dx + dy * dy;
                if (dist_sq <= DayNightConfig::MOON_GLOW_RADIUS * DayNightConfig::MOON_GLOW_RADIUS &&
                    dist_sq > DayNightConfig::MOON_RADIUS * DayNightConfig::MOON_RADIUS) {
                    int px = moon_x + dx;
                    int py = moon_y + dy;
                    if (px >= 0 && px < DayNightConfig::SCREEN_WIDTH &&
                        py >= 0 && py < DayNightConfig::HORIZON_Y) {
                        canvas_buffer[py * DayNightConfig::SCREEN_WIDTH + px] = glow_color;
                    }
                }
            }
        }

        // Draw moon body
        lv_color_t moon_color = lv_color_hex(DayNightConfig::MOON_COLOR);
        drawFilledCircle(moon_x, moon_y, DayNightConfig::MOON_RADIUS, moon_color);

        // Draw crescent shadow - SAME SIZE as moon, offset to create crescent shape
        // (two overlapping same-size circles create a proper crescent)
        drawFilledCircle(moon_x + 14, moon_y, DayNightConfig::MOON_RADIUS, shadow_color);
    }

    void drawMountainLayer(const int* peaks, int num_peaks, int base_y, lv_color_t color) {
        for (int x = 0; x < DayNightConfig::SCREEN_WIDTH; x++) {
            int peak_y = base_y;

            // Find y height at this x by interpolating between peaks
            for (int i = 0; i < num_peaks - 1; i++) {
                int x1 = peaks[i * 2];
                int y1 = peaks[i * 2 + 1];
                int x2 = peaks[(i + 1) * 2];
                int y2 = peaks[(i + 1) * 2 + 1];

                if (x >= x1 && x <= x2) {
                    float t = (float)(x - x1) / (x2 - x1);
                    peak_y = y1 + (int)((y2 - y1) * t);
                    break;
                }
            }

            // Fill from peak down to base
            for (int y = peak_y; y < base_y; y++) {
                if (y >= 0 && y < DayNightConfig::SCREEN_HEIGHT) {
                    canvas_buffer[y * DayNightConfig::SCREEN_WIDTH + x] = color;
                }
            }
        }
    }

    void drawMountains() {
        uint32_t far_c, mid_c, near_c;
        getMountainColors(far_c, mid_c, near_c);

        // Far mountains
        drawMountainLayer(mtn_peaks_far, 10, DayNightConfig::HORIZON_Y,
            lv_color_hex(far_c));

        // Mid mountains (Mt. Fuji)
        drawMountainLayer(mtn_peaks_mid, 9, DayNightConfig::RIVER_TOP,
            lv_color_hex(mid_c));

        // Near mountains
        drawMountainLayer(mtn_peaks_near, 9, DayNightConfig::RIVER_TOP + 20,
            lv_color_hex(near_c));
    }

    void drawRiver() {
        // Get sky bottom color for reflection
        uint32_t sky_top, sky_bottom;
        getSkyColors(sky_top, sky_bottom);

        int r_base, g_base, b_base;
        extractRGB(sky_bottom, r_base, g_base, b_base);

        // Darken the reflection color
        r_base = (int)(r_base * 0.6f);
        g_base = (int)(g_base * 0.6f);
        b_base = (int)(b_base * 0.7f);  // Keep more blue

        for (int y = DayNightConfig::RIVER_TOP; y < DayNightConfig::RIVER_BOTTOM; y++) {
            // Calculate ripple offset for this row
            float row_phase = ripple_phase + y * 0.15f;
            float wave = sin(row_phase) * DayNightConfig::RIPPLE_AMPLITUDE;

            // Vertical gradient within river (lighter at top for sky reflection)
            float river_t = (float)(y - DayNightConfig::RIVER_TOP) /
                           (DayNightConfig::RIVER_BOTTOM - DayNightConfig::RIVER_TOP);

            for (int x = 0; x < DayNightConfig::SCREEN_WIDTH; x++) {
                // Horizontal wave effect
                float h_wave = sin(row_phase + x * 0.02f) * 0.1f;

                // Calculate color with wave modulation
                int r = (int)(r_base * (1.0f - river_t * 0.3f + h_wave));
                int g = (int)(g_base * (1.0f - river_t * 0.3f + h_wave));
                int b = (int)(b_base * (1.0f - river_t * 0.2f + h_wave));

                // Clamp values
                r = max(0, min(255, r));
                g = max(0, min(255, g));
                b = max(0, min(255, b));

                lv_color_t color = lv_color_make(r, g, b);
                canvas_buffer[y * DayNightConfig::SCREEN_WIDTH + x] = color;
            }

            // Add sparkles distributed across the river width
            if (abs(wave) > DayNightConfig::RIPPLE_AMPLITUDE * 0.7f) {
                lv_color_t sparkle_color;
                bool show_sparkle = false;

                // Daytime sparkles - bright white (sun reflection)
                if (day_time > 0.15f && day_time < 0.55f) {
                    sparkle_color = lv_color_hex(0xFFFFFF);
                    show_sparkle = true;
                }
                // Nighttime sparkles - soft silver (moonlight reflection)
                else if (day_time > 0.65f || day_time < 0.10f) {
                    sparkle_color = lv_color_hex(0xC0C8D0);
                    show_sparkle = true;
                }

                if (show_sparkle) {
                    // Multiple sparkle positions across the river
                    for (int i = 0; i < 5; i++) {
                        // Distribute sparkles across width with different phases
                        float phase_offset = i * 1.257f;  // ~2*PI/5 for even distribution
                        int sparkle_x = (int)(100 + i * 150 + sin(ripple_phase * 2 + y * 0.1f + phase_offset) * 40);

                        if (sparkle_x >= 0 && sparkle_x < DayNightConfig::SCREEN_WIDTH) {
                            canvas_buffer[y * DayNightConfig::SCREEN_WIDTH + sparkle_x] = sparkle_color;
                        }
                    }
                }
            }
        }
    }

    void drawGround() {
        lv_color_t ground_color = lv_color_hex(DayNightConfig::GROUND_COLOR);

        // Darken ground at night
        if (day_time > 0.60f || day_time < 0.15f) {
            int r, g, b;
            extractRGB(DayNightConfig::GROUND_COLOR, r, g, b);
            r = (int)(r * 0.5f);
            g = (int)(g * 0.5f);
            b = (int)(b * 0.5f);
            ground_color = lv_color_make(r, g, b);
        }

        for (int y = DayNightConfig::GROUND_Y; y < DayNightConfig::SCREEN_HEIGHT; y++) {
            for (int x = 0; x < DayNightConfig::SCREEN_WIDTH; x++) {
                canvas_buffer[y * DayNightConfig::SCREEN_WIDTH + x] = ground_color;
            }
        }
    }

    // ========================================================================
    // Rendering Pipeline
    // ========================================================================

    void render() {
        // 1. Sky gradient (background)
        drawSkyGradient();

        // 2. Stars (only visible at night)
        drawStars();

        // 3. Celestial bodies
        drawSun();
        drawMoon();

        // 4. Mountains (3 layers)
        drawMountains();

        // 5. River with ripples
        drawRiver();

        // 6. Ground
        drawGround();

        // Invalidate canvas to trigger display update
        lv_obj_invalidate(canvas);
    }

    // ========================================================================
    // Animation Timer Callback
    // ========================================================================

    static void animationCallback(lv_timer_t* timer) {
        DayNight* dn = (DayNight*)timer->user_data;
        dn->update();
    }

public:
    DayNight() :
        canvas(nullptr),
        canvas_buffer(nullptr),
        animation_timer(nullptr),
        day_time(0.0f),
        ripple_phase(0.0f)
    {
    }

    ~DayNight() {
        if (animation_timer) {
            lv_timer_del(animation_timer);
        }
        if (canvas_buffer) {
            heap_caps_free(canvas_buffer);
        }
    }

    void init() {
        // Initialize random seed
        randomSeed(analogRead(0) + millis());

        // Allocate canvas buffer in PSRAM
        size_t buf_size = DayNightConfig::SCREEN_WIDTH * DayNightConfig::SCREEN_HEIGHT * sizeof(lv_color_t);
        canvas_buffer = (lv_color_t*)heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM);

        if (!canvas_buffer) {
            Serial.println("ERROR: Failed to allocate canvas buffer!");
            return;
        }
        Serial.printf("Canvas buffer allocated: %d bytes in PSRAM\n", buf_size);

        // Create canvas
        canvas = lv_canvas_create(lv_scr_act());
        lv_canvas_set_buffer(canvas, canvas_buffer,
            DayNightConfig::SCREEN_WIDTH, DayNightConfig::SCREEN_HEIGHT, LV_IMG_CF_TRUE_COLOR);
        lv_obj_align(canvas, LV_ALIGN_TOP_LEFT, 0, 0);

        // Generate stars and mountains
        Serial.println("Generating stars...");
        generateStars();

        Serial.println("Generating mountains...");
        generateMountains();

        // Start at dawn (time = 0)
        day_time = 0.0f;
        ripple_phase = 0.0f;

        // Initial render
        render();

        // Create animation timer
        animation_timer = lv_timer_create(animationCallback,
            DayNightConfig::UPDATE_INTERVAL_MS, this);

        Serial.println("Day/Night scene initialized!");
        Serial.printf("Cycle duration: %.0f seconds\n", DayNightConfig::CYCLE_DURATION);
    }

    void update() {
        // Advance time
        day_time += DayNightConfig::TIME_INCREMENT;
        if (day_time >= 1.0f) {
            day_time -= 1.0f;  // Wrap around
        }

        // Update ripple animation
        ripple_phase += DayNightConfig::RIPPLE_SPEED;
        if (ripple_phase > 6.28318f) {
            ripple_phase -= 6.28318f;
        }

        // Render the scene
        render();
    }
};

#endif // DAYNIGHT_H
