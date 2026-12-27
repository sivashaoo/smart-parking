# Smart Parking wiring

Use a classic ESP32 DevKit. Disconnect power while wiring. Power the board by USB and connect every module ground to ESP32 GND. Use the board's USB 5 V rail only if your board exposes it.

| Device | Wiring |
|---|---|
| HC-SR04 | VCC to 5 V, GND to ground, TRIG to GPIO5 |
| HC-SR04 ECHO | ECHO through 10 kΩ to GPIO18, then 15 kΩ from the GPIO18 junction to ground |
| SSD1306 OLED | 128 × 64 I²C module compatible with 3.3 V. VCC to 3V3, GND to ground, SDA to GPIO21, SCL to GPIO22 |
| Red LED | GPIO2 through 330 Ω to anode, cathode to GND |
| Green LED | GPIO26 through a separate 330 Ω resistor to anode, cathode to GND |
| Buzzer | Active-HIGH 3.3 V active buzzer module with onboard driver. VCC to 3V3, GND to ground, SIG to GPIO25. Fit a 10 kΩ pull-down between SIG and ground |

**Do not connect ECHO directly to GPIO18.** The divider reduces a nominal 5 V pulse to 3.0 V. Use 1% resistors. The buzzer uses GPIO25 only as a control signal. A bare two-pin buzzer requires a separate driver.

If the screen stays blank, check SDA and SCL, the I²C address and the controller type. This sketch targets SSD1306, not SH1106. If FAULT persists, check the divider, shared ground and target alignment. Use a flat backstop even when the bay is empty.

[Wiring diagram](circuit-diagram.svg) · [Ultrasonic sensor pin reference](https://learn.adafruit.com/ultrasonic-sonar-distance-sensors/pinouts)
