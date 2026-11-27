// Garage Motion Sensor
// ESP32 + HC-SR501 PIR + photoresistor, exposed to Apple HomeKit via HomeSpan.
//
// Reports "occupied" when motion is detected in the dark. Occupancy clears
// after COOLDOWN_MS without motion, or immediately once the space is bright.

#include "HomeSpan.h"
#include "config.h"

struct GarageOccupancySensor : Service::OccupancySensor {
  SpanCharacteristic *occupancy;
  const int pirPin;
  const int lightPin;

  bool isOccupied = false;
  unsigned long lastMotionTime = 0;
  unsigned long lastReadingTime = 0;  // per-instance (was a function-level static)

  GarageOccupancySensor(int pirPin, int lightPin)
      : Service::OccupancySensor(), pirPin(pirPin), lightPin(lightPin) {
    occupancy = new Characteristic::OccupancyDetected(0);
    pinMode(pirPin, INPUT);
    // analogRead() configures the ADC pin itself; no pinMode needed.
  }

  // Average a few ADC readings to smooth out noise.
  int readLightLevel() {
    long sum = 0;
    for (int i = 0; i < ADC_SAMPLES; i++) sum += analogRead(lightPin);
    return sum / ADC_SAMPLES;
  }

  void setOccupied(bool state) {
    isOccupied = state;
    occupancy->setVal(state ? 1 : 0);
  }

  void loop() override {
    unsigned long now = millis();
    if (now - lastReadingTime < READ_INTERVAL_MS) return;
    lastReadingTime = now;

    bool motion = digitalRead(pirPin) == HIGH;
    int lightLevel = readLightLevel();
    bool isDark = lightLevel > DARK_ENTER_THRESHOLD;
    bool isBright = lightLevel <= BRIGHT_EXIT_THRESHOLD;

    // 1. Motion handling
    if (motion) {
      if (isOccupied) {
        // Already occupied: any motion keeps it occupied, regardless of light.
        lastMotionTime = now;
      } else if (isDark) {
        // Not occupied: only trigger when it's dark.
        lastMotionTime = now;
        setOccupied(true);
        Serial.printf("OCCUPIED - light: %d\n", lightLevel);
      }
    }

    // 2. Exit conditions: cooldown expired, or space became bright
    if (isOccupied) {
      bool cooldownExpired = (now - lastMotionTime > COOLDOWN_MS);
      if (cooldownExpired || isBright) {
        setOccupied(false);
        Serial.printf("CLEAR - %s (light: %d)\n",
                      isBright ? "bright" : "cooldown expired", lightLevel);
      }
    }
  }
};

void setup() {
  Serial.begin(115200);
  homeSpan.begin(Category::Sensors, "ESP32 Motion Sensor");

  new SpanAccessory();
    new Service::AccessoryInformation();
      new Characteristic::Name("Motion Sensor");
      new Characteristic::Manufacturer("DIY");
      new Characteristic::SerialNumber("001");
      new Characteristic::Model("ESP32-PIR");
      new Characteristic::FirmwareRevision("1.1");
      new Characteristic::Identify();

    new GarageOccupancySensor(PIR_PIN, LIGHT_SENSOR_PIN);
}

void loop() {
  homeSpan.poll();
}
