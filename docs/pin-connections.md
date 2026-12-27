# Pin connections

GPIO assignments are taken from the supplied ESP32 sketch:

- SW-420 DO → ESP32 GPIO 23
- SIM800L TXD → ESP32 GPIO 16 (UART1 RX)
- SIM800L RXD ← ESP32 GPIO 17 (UART1 TX)
- NEO-6M TX → ESP32 GPIO 4 (UART2 RX)
- NEO-6M RX ← ESP32 GPIO 2 (UART2 TX, optional if GPS is receive-only)
- Common GND between modules and ESP32

UART baud rates: SIM800L 9600, GPS 9600, USB Serial Monitor 115200.

**Power warning:** SIM800L requires a suitable regulated supply capable of handling current bursts. Do not power it from the ESP32 3.3 V pin. Check the exact module documentation, voltage levels and wiring before connecting.
