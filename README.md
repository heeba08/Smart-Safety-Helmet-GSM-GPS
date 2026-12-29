# Smart Safety Helmet with Wireless GSM Communication (Hardware)

An ESP32-based academic prototype that uses an SW-420 vibration sensor, SIM800L GSM module and NEO-6M GPS module to send emergency SMS alerts with location information.

> **Safety note:** This is an educational prototype, not a certified crash detector or safety device. The SW-420 detects vibration and can produce false alarms or miss impacts. Do not rely on it for real-world emergency protection.

## Implemented features
- SW-420 vibration trigger on ESP32 GPIO 23.
- GPS parsing with TinyGPSPlus and a Google Maps link in the SMS when coordinates are available.
- SMS alerts to multiple configured contacts.
- Automatic call to the first configured contact.
- Up to two retries after the initial SMS attempt.
- Three-minute alert cooldown.
- Serial Monitor commands: `TRIG`, `LOGDUMP`, and `AT>...`.
- 200-entry in-memory circular diagnostic log.

## Components
- ESP32 development board
- SW-420 vibration sensor module
- SIM800L GSM module and active SIM Card
- NEO-6M GPS module
- Suitable regulated power supplies, antennas and jumper wires

## Pin connections from the firmware

| Signal | ESP32 GPIO |
|---|---:|
| SW-420 digital output | 23 |
| SIM800L TXD → ESP32 RX (UART1) | 16 |
| ESP32 TX (UART1) → SIM800L RXD | 17 |
| NEO-6M TX → ESP32 RX (UART2) | 4 |
| ESP32 TX (UART2) → NEO-6M RX | 2 |

SIM800L and GPS UARTs use 9600 baud; USB Serial Monitor uses 115200 baud. Connect module grounds to a common ground. Verify your specific breakout-board pinout and logic levels before wiring.

**Power warning:** Do not power SIM800L from the ESP32 3.3 V pin. It needs a suitable regulated supply capable of handling current bursts. Follow the module manufacturer's voltage/current requirements and use appropriate level shifting if required.

## Setup
1. Install Arduino IDE and ESP32 board support.
2. Install the `TinyGPSPlus` library using Arduino Library Manager.
3. Open `smart_helmet.ino`, select your ESP32 board and COM port.
4. In your local copy, replace `+91XXXXXXXXXX` in `FAMILY_NUMBERS` with authorized test numbers. **Never publish personal phone numbers in a public repository.**
5. Upload the sketch and open Serial Monitor at 115200 baud.

## Serial commands
- `TRIG` — simulate a vibration event and run the alert sequence.
- `LOGDUMP` — print recent buffered logs.
- `AT>AT` — send an AT command to the SIM800L.
- `AT>AT+CSQ` — check GSM signal quality.
- `AT>AT+CREG?` — check network registration.

## Workflow
1. ESP32 initializes the sensor and serial interfaces and checks the GSM modem.
2. A rising edge from the SW-420 sets the trigger flag.
3. The firmware checks the cooldown, then waits up to 30 seconds for a fresh GPS fix.
4. If available, GPS coordinates are included in a Google Maps URL; otherwise an SMS without coordinates is sent.
5. SMS messages are sent to configured contacts, then the first contact is called.
6. Diagnostic messages are printed and retained in the circular log buffer.

## Limitations and future work
The supplied firmware does **not** implement an accelerometer-based crash algorithm, battery monitoring, low-battery alerts, a buzzer, helmet-wear detection, cloud monitoring or a mobile app. These may be considered as future enhancements. GSM delivery depends on network coverage, SIM service, antenna and stable power. Validate the system carefully and document test results before making performance claims.

## Repository structure
```text
Smart-Safety-Helmet-GSM-GPS/
├── smart_helmet.ino
├── README.md
└── docs/
    └── pin-connections.md
```

## Author
Heeba Ramya R  
Computer Science and Engineering
