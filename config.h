// config.h — pins and tuning values for the garage motion sensor.
// All values here match the deployed (tested) build.
#pragma once

// ---- Pins ----
#define PIR_PIN            13   // HC-SR501 digital output
#define LIGHT_SENSOR_PIN   34   // Photoresistor divider -> GPIO 34 (ADC1_CH6).
                                // Must be an ADC1 pin: ADC2 is unavailable while WiFi is on.

// ---- Light thresholds (raw 12-bit ADC counts, 0–4095) ----
// In this wiring a HIGHER reading means DARKER.
// The gap between the two values is hysteresis, so readings that hover
// around a single threshold can't make the sensor flicker on and off.
#define DARK_ENTER_THRESHOLD   1100  // Motion only counts when reading is ABOVE this (dark)
#define BRIGHT_EXIT_THRESHOLD   700  // Occupancy clears early if reading drops to/below this (bright)

// ---- Timing ----
#define COOLDOWN_MS        120000UL  // Clear occupancy after 2 min with no motion
#define READ_INTERVAL_MS     1000UL  // Sample sensors once per second

// ---- Light sensor smoothing ----
#define ADC_SAMPLES 4  // Readings averaged per sample to reduce ADC noise (1 = no averaging)
