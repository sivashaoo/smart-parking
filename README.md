# Smart Parking

One ESP32 monitors a model parking bay using an HC-SR04. A 128 × 64 SSD1306 OLED shows the measured gap, occupancy, elapsed time and estimated fee. The same data is available over USB serial.

[Open the Arduino sketch](SmartParking/SmartParking.ino) · [Hardware connections](hardware/connections.md)

![Smart parking wiring guide](hardware/circuit-diagram.svg)

## Components Required

| Quantity | Component | Purpose |
| --- | --- | --- |
| 1 | Classic ESP32 DevKit | Controller |
| 1 | HC-SR04 | Distance measurement |
| 1 | SSD1306 128×64 I²C OLED (3.3 V compatible) | Parking display; serial works without it |
| 1 each | Red and green LEDs | Occupancy indicators |
| 2 | 330 Ω resistors | LED current limits |
| 2 | 10 kΩ resistors | ECHO divider and buzzer pull-down |
| 1 | 15 kΩ resistor (1% with divider 10 kΩ) | ECHO divider |
| 1 | Active-HIGH 3.3 V buzzer module with driver | Alert |
| 1 | USB cable / suitable USB power supply | Board power and programming |
| As needed | Breadboard and jumper wires | Low-voltage bench connections |

## Set up the model

1. Mount the sensor facing a flat backstop about 50 cm away. A model vehicle should bring the measured gap below 35 cm. Follow the wiring guide, especially the ECHO divider.
2. Install **esp32 by Espressif Systems** in Arduino IDE Boards Manager. Install **Adafruit SSD1306** and **Adafruit GFX Library** with their dependencies in Library Manager.
3. Open `SmartParking/SmartParking.ino`, select your classic ESP32 DevKit and serial port, then upload. Open Serial Monitor at **115200 baud**. If the display is absent, serial output still works.
4. Adjust `ENTER_CM` and `EXIT_CM` for your model. Keep the entry threshold below the exit threshold. Set `OLED_ADDR` to match your display (default 0x3C).

## Bench test

| Test | Expected result |
|---|---|
| Start with a clear 50 cm gap | Green LED, VACANT |
| Move a model car to 25 cm | Red LED, short beep, timer starts |
| Move it to 37 cm | Occupied state holds |
| Remove it after 10 seconds | Green LED, exit beep, last duration and estimated Rs 10 |
| Aim at a target beyond range | Both LEDs flash, FAULT and one longer beep |

The controller samples every 250 ms and requires three consecutive readings to change state. A gap of 35 cm or less confirms occupancy. A gap of 40 cm or more confirms vacancy. Between them the previous state holds. At startup this band leaves the screen on CHECKING.

## Timing and fees

The example rate is **Rs 10 per started hour**. Change `RATE_RS` in the sketch to adjust it. A 60-minute session costs Rs 10 in this example, while 61 minutes costs Rs 20. The last result stays visible until the next arrival or fault.

If tracking fails during a session, its fee is discarded. Clear the bay before starting a new session. Power loss resets all data. A vehicle already present at boot is timed from first confirmation. This tabletop demonstration does not collect payments or distinguish a vehicle from another object.

**Author** Sivasahoo · [Original mini project](https://github.com/sivashaoo/mini-projects/tree/main/smart-parking)
