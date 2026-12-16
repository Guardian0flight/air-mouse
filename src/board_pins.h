// Pin map for the Waveshare ESP32-S3-Touch-LCD-1.69 (from Waveshare's schematic).
#pragma once

// ---- LCD (ST7789V2, 240x280, SPI) ----
#define LCD_DC    4
#define LCD_CS    5
#define LCD_SCK   6
#define LCD_MOSI  7
#define LCD_RST   8
#define LCD_BL    15
#define LCD_WIDTH  240
#define LCD_HEIGHT 280
#define LCD_ROW_OFFSET 20

// ---- Shared I2C bus: touch, IMU, RTC ----
#define I2C_SDA   11
#define I2C_SCL   10
#define TP_RST    13
#define TP_INT    14
#define CST816_ADDR  0x15
#define QMI8658_ADDR 0x6B
#define PCF85063_ADDR 0x51

// ---- Battery: 200k/100k divider into GPIO1 ----
#define BAT_ADC   1
#define BAT_DIVIDER 3.0f

// ---- Power / buzzer ----
// Waveshare changed these pins between board revisions. Newer boards (the ones
// with 8 MB PSRAM, which occupies GPIO33-37) use the "new" pins below.
// If your board is an early one, set BOARD_REV_OLD to 1.
#ifndef BOARD_REV_OLD
#define BOARD_REV_OLD 0
#endif
#if BOARD_REV_OLD
#define BUZZER_PIN 33
#define SYS_EN     35   // drive HIGH to stay on when running from battery
#define SYS_OUT    36   // reads the PWR button
#else
#define BUZZER_PIN 42
#define SYS_EN     41
#define SYS_OUT    40
#endif

// ---- Built-in BOOT button ----
#define BOOT_BTN  0

// ---- External buttons (step 4). Wire each between the pin and GND. ----
// These GPIOs are brought out to pads on the board.
#define BTN_LEFT   2
#define BTN_RIGHT  17
#define BTN_AIR    18
