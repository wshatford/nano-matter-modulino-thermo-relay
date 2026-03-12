Arduino Nano Matter example using Modulino Thermo and Latch Relay with Google Home (Matter) integration.
# Nano Matter + Modulino Thermo + Latch Relay Example

Example project demonstrating how to use:

- **Arduino Nano Matter**
- **Nano Connector Carrier**
- **Modulino Thermo**
- **Modulino Latch Relay**

to create a **Matter temperature and humidity sensor** with an optional **temperature-controlled relay**.

The device publishes environmental data to Matter and can be added to ecosystems such as **Google Home**.

---

## Features

- Publishes **temperature** to Matter
- Publishes **humidity** to Matter
- Optional **relay control based on temperature**
- Optional **LED blink when data is published**
- Reduced network traffic by publishing only when values change

---

## Hardware Required

- Arduino Nano Matter
- Arduino Nano Connector Carrier
- Modulino Thermo
- Modulino Latch Relay (optional)

---

## Library Dependencies

Included in the Arduino Nano Matter core:

- Matter
- Modulino

---

## How It Works

1. The **Modulino Thermo** module reads temperature and humidity.
2. Temperature and humidity are published to **Matter endpoints**.
3. If enabled, the **relay turns on when temperature falls below a threshold**.
4. Google Home (or other Matter controller) receives the sensor data.

Matter requires temperature values in **Celsius**, but controllers such as Google Home may display the value in **Fahrenheit**.

---

## Relay Behavior

If enabled, the relay operates as a simple thermostat:
