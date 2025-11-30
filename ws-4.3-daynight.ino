/**
 * @file ws-4.3-daynight.ino
 * @brief Day/Night Cycle Scenic Animation for Waveshare ESP32-S3-Touch-LCD-4.3
 *
 * An autonomous ambient display featuring:
 * - Layered mountains with atmospheric depth
 * - Sun rising and setting in a smooth arc
 * - Moon with stars at night
 * - River with gentle ripple animation
 * - Full day/night cycle over 2 minutes
 *
 * Hardware: Waveshare ESP32-S3-Touch-LCD-4.3 (800x480, GT911 touch)
 */

#include <Arduino.h>
#include <esp_display_panel.hpp>
#include <lvgl.h>
#include "lvgl_v8_port.h"
#include "daynight.h"

using namespace esp_panel::drivers;
using namespace esp_panel::board;

// Global day/night scene instance
DayNight* scene = nullptr;

void setup() {
    Serial.begin(115200);
    Serial.println("ESP32-S3 Day/Night Scene");
    Serial.println("========================");

    // Initialize board (LCD + Touch + IO Expander)
    Serial.println("Initializing board...");
    Board* board = new Board();
    board->init();

#if LVGL_PORT_AVOID_TEARING_MODE
    // Configure frame buffers for anti-tearing
    auto lcd = board->getLCD();
    lcd->configFrameBufferNumber(LVGL_PORT_DISP_BUFFER_NUM);

#if ESP_PANEL_DRIVERS_BUS_ENABLE_RGB && CONFIG_IDF_TARGET_ESP32S3
    // Configure bounce buffer for RGB LCD on ESP32-S3
    auto lcd_bus = lcd->getBus();
    if (lcd_bus->getBasicAttributes().type == ESP_PANEL_BUS_TYPE_RGB) {
        static_cast<BusRGB*>(lcd_bus)->configRGB_BounceBufferSize(
            lcd->getFrameWidth() * 10
        );
    }
#endif
#endif

    // Start board
    if (!board->begin()) {
        Serial.println("ERROR: Board initialization failed!");
        while (1) { delay(1000); }
    }
    Serial.println("Board initialized successfully");

    // Initialize LVGL
    Serial.println("Initializing LVGL...");
    if (!lvgl_port_init(board->getLCD(), board->getTouch())) {
        Serial.println("ERROR: LVGL initialization failed!");
        while (1) { delay(1000); }
    }
    Serial.println("LVGL initialized successfully");

    // Create Day/Night Scene
    Serial.println("Creating Day/Night Scene...");
    lvgl_port_lock(-1);
    scene = new DayNight();
    scene->init();
    lvgl_port_unlock();

    Serial.println("========================");
    Serial.println("Day/Night Scene Ready!");
    Serial.println("Watch the day cycle...");
}

void loop() {
    // LVGL timer handles animation via callback
    // Just need a small delay to prevent watchdog issues
    delay(5);
}
