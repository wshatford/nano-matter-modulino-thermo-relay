/*
  Nano Matter + Nano Connector Carrier + Modulino Thermo + Modulino Latch Relay
  License: MIT
  Copyright (c) 2026 Will Shatford

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.

  Description:
  - Publishes Modulino Thermo temperature and humidity to Matter.
  - Temperature is sent to Matter in Celsius, as required by Matter.
  - Google Home may display temperature in Fahrenheit based on user settings.
  - Optionally controls a Modulino Latch Relay based on a Fahrenheit threshold.
  - Optionally blinks the built-in LED when new Matter data is published.

  Notes:
  - If reusing a Nano Matter board that was previously commissioned as another
    Matter device, decommission it before uploading this sketch.
  - If the old device still exists in Google Home, remove it there as well
    before commissioning this sketch.
  - Ref: https://docs.arduino.cc/tutorials/nano-matter/user-manual/#matter

  Note:  This may be obvious, but to be sure...  when attaching the 
    Nano Connector Carrier to the Nano board make sure the USB label
    on the Connector is on the same side as the USB on the Nano.
*/

#include <Matter.h>
#include <MatterHumidity.h>
#include <MatterTemperature.h>
#include <Modulino.h>

/* -------------------------------------------------------------------------- */
/* Configuration                                                              */
/* -------------------------------------------------------------------------- */

static const bool ENABLE_RELAY = true;
static const bool ENABLE_LED_BLINK = true;

static const float RELAY_ON_BELOW_TEMP_F = 65.0f;

static const unsigned long PUBLISH_INTERVAL_MS = 5000;

// Only publish when readings change by at least these amounts
static const float TEMP_PUBLISH_DELTA_F = 1.0f;
static const float HUMIDITY_PUBLISH_DELTA_PERCENT = 1.0f;

/* -------------------------------------------------------------------------- */
/* Matter and Modulino objects                                                */
/* -------------------------------------------------------------------------- */

MatterTemperature matterTempSensor;
MatterHumidity matterHumiditySensor;

ModulinoThermo thermo;
ModulinoLatchRelay relay;

/* -------------------------------------------------------------------------- */
/* State                                                                      */
/* -------------------------------------------------------------------------- */

static bool relayAvailable = false;
static bool relayIsOn = false;

static unsigned long lastPublishMs = 0;

static float lastPublishedTempF = -1000.0f;
static float lastPublishedHumidity = -1000.0f;

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

static float cToF(float tempC) {
  return (tempC * 9.0f / 5.0f) + 32.0f;
}

static void blinkLed() {
  if (!ENABLE_LED_BLINK) {
    return;
  }

  digitalWrite(LED_BUILTIN, LOW);
  delay(100);
  digitalWrite(LED_BUILTIN, HIGH);
}

static void relayOn() {
  if (!relayAvailable || relayIsOn) {
    return;
  }

  Serial.println("Turning relay ON.");
  relay.set();      // Verified on your hardware/library version
  relayIsOn = true;
}

static void relayOff() {
  if (!relayAvailable || !relayIsOn) {
    return;
  }

  Serial.println("Turning relay OFF.");
  relay.reset();    // Verified on your hardware/library version
  relayIsOn = false;
}

static void updateRelay(float tempF) {
  if (!ENABLE_RELAY || !relayAvailable) {
    return;
  }

  if (tempF < RELAY_ON_BELOW_TEMP_F) {
    relayOn();
  } else {
    relayOff();
  }
}

static void printPairingInfoIfNeeded() {
  if (!Matter.isDeviceCommissioned()) {
    Serial.println("Matter device is not commissioned.");
    Serial.println("Use this code to add it to Google Home:");

    Serial.print("Manual pairing code: ");
    Serial.println(Matter.getManualPairingCode().c_str());

    Serial.print("QR code URL: ");
    Serial.println(Matter.getOnboardingQRCodeUrl().c_str());
  } else {
    Serial.println("Matter device is already commissioned.");
  }
}

/* -------------------------------------------------------------------------- */
/* Setup                                                                      */
/* -------------------------------------------------------------------------- */

void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println();
  Serial.println("Nano Matter + Modulino Thermo + Latch Relay");

  if (ENABLE_LED_BLINK) {
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, HIGH);
    Serial.println("LED blink on publish is enabled.");
  }

  Serial.println("Initializing Modulino...");
  Modulino.begin();

  Serial.println("Initializing Modulino Thermo...");
  if (!thermo.begin()) {
    Serial.println("ERROR: Modulino Thermo not detected.");
    while (1) {
      delay(1000);
    }
  }
  Serial.println("Modulino Thermo detected.");

  if (ENABLE_RELAY) {
    Serial.println("Initializing Modulino Latch Relay...");
    if (!relay.begin()) {
      Serial.println("Relay module not detected. Relay control disabled.");
      relayAvailable = false;
    } else {
      relayAvailable = true;
      relayIsOn = false;
      relayOff();  // start from known OFF state

      Serial.printf(
        "Relay control enabled. Relay turns ON below %.2f F.\n",
        RELAY_ON_BELOW_TEMP_F
      );
    }
  } else {
    Serial.println("Relay control disabled in configuration.");
  }

  Serial.println("Starting Matter...");
  Matter.begin();
  delay(1000);

  printPairingInfoIfNeeded();

  matterTempSensor.begin();
  matterHumiditySensor.begin();

  while (!Matter.isDeviceCommissioned()) {
    delay(200);
  }

  Serial.println("Waiting for Thread network...");
  while (!Matter.isDeviceThreadConnected()) {
    delay(200);
  }
  Serial.println("Connected to Thread network.");

  Serial.println("Waiting for Matter endpoints to come online...");
  while (!matterTempSensor.is_online() || !matterHumiditySensor.is_online()) {
    delay(200);
  }
  Serial.println("Matter sensors are now online.");

  lastPublishMs = millis();
}

/* -------------------------------------------------------------------------- */
/* Loop                                                                       */
/* -------------------------------------------------------------------------- */

void loop() {
  if (millis() - lastPublishMs >= PUBLISH_INTERVAL_MS) {
    lastPublishMs = millis();

    float tempC = thermo.getTemperature();
    float humidity = thermo.getHumidity();
    float tempF = cToF(tempC);

    updateRelay(tempF);

    bool publishTemp = abs(tempF - lastPublishedTempF) >= TEMP_PUBLISH_DELTA_F;
    bool publishHumidity =
      abs(humidity - lastPublishedHumidity) >= HUMIDITY_PUBLISH_DELTA_PERCENT;

    if (publishTemp) {
      Serial.printf("Temperature changed: %.2f F\n", tempF);
      matterTempSensor.set_measured_value_celsius(tempC);
      lastPublishedTempF = tempF;
    }

    if (publishHumidity) {
      Serial.printf("Humidity changed: %.2f %%\n", humidity);
      matterHumiditySensor.set_measured_value(humidity);
      lastPublishedHumidity = humidity;
    }

    if (publishTemp || publishHumidity) {
      blinkLed();
    }
  }

  delay(500);
}