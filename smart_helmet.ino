// Smart Safety Helmet - ESP32 verbose logging version
// SW-420 + SIM800L + NEO-6M GPS
// Public repository version: replace placeholder contacts only in your local copy.

#include <Arduino.h>
#include <HardwareSerial.h>
#include <TinyGPSPlus.h>

#define VIB_PIN 23
#define SIM800_TX 17
#define SIM800_RX 16
#define GPS_TX 4
#define GPS_RX 2

// Replace locally with authorized test contacts. Do not publish real numbers.
const char *FAMILY_NUMBERS[] = {"+91XXXXXXXXXX", "+91XXXXXXXXXX"};
const uint8_t NUM_FAMILY = sizeof(FAMILY_NUMBERS) / sizeof(FAMILY_NUMBERS[0]);

volatile bool vibTriggered = false;
unsigned long lastAlertMillis = 0;
const unsigned long ALERT_COOLDOWN_MS = 3UL * 60UL * 1000UL;
const unsigned long GPS_WAIT_MS = 30000UL;
const uint8_t SMS_RETRY = 2;
const unsigned long SIMCMD_RESP_TIMEOUT = 10000UL;

const int LOG_CAP = 200;
String logBuf[LOG_CAP];
int logIdx = 0, logCount = 0;

void addLog(const String &level, const String &msg) {
  String line = "[" + String(millis()) + "ms] " + level + ": " + msg;
  Serial.println(line);
  logBuf[logIdx] = line;
  logIdx = (logIdx + 1) % LOG_CAP;
  if (logCount < LOG_CAP) logCount++;
}

HardwareSerial sim800(1);
HardwareSerial gpsSerial(2);
TinyGPSPlus gps;

void IRAM_ATTR vibISR() { vibTriggered = true; }

String sendAtCommand(const String &cmd, unsigned long timeoutMs = SIMCMD_RESP_TIMEOUT) {
  addLog("SIM:TX", cmd);
  sim800.println(cmd);
  String resp = "";
  unsigned long start = millis();
  while (millis() - start < timeoutMs) {
    while (sim800.available()) resp += (char)sim800.read();
    if (resp.indexOf("\nOK") != -1 || resp.indexOf("OK\r") != -1 ||
        resp.indexOf("ERROR") != -1 || resp.indexOf("+CMGS:") != -1 ||
        resp.indexOf("NO CARRIER") != -1 || resp.indexOf("BUSY") != -1) break;
    delay(10);
  }
  resp.trim();
  if (resp.length()) addLog("SIM:RSP", resp);
  return resp;
}

bool sendSmsToNumber(const char *number, const String &message) {
  for (uint8_t attempt = 0; attempt <= SMS_RETRY; ++attempt) {
    addLog("INFO", "Sending SMS to " + String(number) + " attempt " + String(attempt + 1));
    sendAtCommand("AT"); delay(200);
    sendAtCommand("AT+CMGF=1"); delay(200);
    addLog("SIM:TX", String("AT+CMGS=\"") + number + "\"");
    sim800.print("AT+CMGS=\""); sim800.print(number); sim800.println("\"");
    delay(200);
    sim800.print(message); delay(200); sim800.write(0x1A);

    unsigned long start = millis();
    bool ok = false;
    String acc = "";
    while (millis() - start < SIMCMD_RESP_TIMEOUT) {
      while (sim800.available()) acc += (char)sim800.read();
      if (acc.indexOf("+CMGS:") != -1 || acc.indexOf("OK") != -1) { ok = true; break; }
      if (acc.indexOf("ERROR") != -1) break;
      delay(20);
    }
    acc.trim();
    if (acc.length()) addLog("SIM:RSP", acc);
    if (ok) { addLog("INFO", String("SMS to ") + number + " succeeded"); return true; }
    addLog("WARN", String("SMS to ") + number + " failed attempt " + String(attempt + 1));
    delay(500);
  }
  addLog("ERROR", String("SMS to ") + number + " failed after retries");
  return false;
}

void sendSMSAll(const String &message) {
  for (uint8_t i = 0; i < NUM_FAMILY; ++i) {
    sendSmsToNumber(FAMILY_NUMBERS[i], message);
    delay(500);
  }
}

void callPrimary() {
  if (NUM_FAMILY == 0) return;
  addLog("INFO", String("Calling primary: ") + FAMILY_NUMBERS[0]);
  sendAtCommand(String("ATD") + FAMILY_NUMBERS[0] + ";", 10000);
  delay(15000);
  sendAtCommand("ATH", 2000);
}

bool getGpsLocation(double &lat, double &lng) {
  unsigned long start = millis();
  while (millis() - start < GPS_WAIT_MS) {
    while (gpsSerial.available()) gps.encode(gpsSerial.read());
    if (gps.location.isValid() && gps.location.isUpdated()) {
      lat = gps.location.lat(); lng = gps.location.lng();
      addLog("GPS", String("Fresh fix: ") + String(lat, 6) + "," + String(lng, 6));
      return true;
    }
    delay(10);
  }
  if (gps.location.isValid()) {
    lat = gps.location.lat(); lng = gps.location.lng();
    addLog("GPS", String("Last-known fix: ") + String(lat, 6) + "," + String(lng, 6));
    return true;
  }
  addLog("GPS", "No fix available");
  return false;
}

void dumpLogs() {
  addLog("CMD", "Dumping last log lines...");
  int idx = (logIdx - logCount + LOG_CAP) % LOG_CAP;
  for (int i = 0; i < logCount; ++i) Serial.println(logBuf[(idx + i) % LOG_CAP]);
  addLog("CMD", "End log dump");
}

void processSerialCommands() {
  if (!Serial.available()) return;
  String s = Serial.readStringUntil('\n'); s.trim();
  if (!s.length()) return;
  if (s.equalsIgnoreCase("LOGDUMP")) { dumpLogs(); return; }
  if (s.equalsIgnoreCase("TRIG")) {
    addLog("CMD", "Manual TRIG received via Serial"); vibTriggered = true; return;
  }
  if (s.startsWith("AT>")) {
    String cmd = s.substring(3);
    addLog("CMD", String("User AT> ") + cmd);
    String r = sendAtCommand(cmd);
    addLog("CMD", String("User AT response: ") + r); return;
  }
  addLog("CMD", String("Unknown command: ") + s);
  addLog("CMD", "Commands: LOGDUMP   TRIG   AT>YOUR_COMMAND");
}

void setup() {
  Serial.begin(115200); delay(200);
  addLog("INFO", "Booting verbose logger");
  pinMode(VIB_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(VIB_PIN), vibISR, RISING);
  gpsSerial.begin(9600, SERIAL_8N1, GPS_TX, GPS_RX);
  sim800.begin(9600, SERIAL_8N1, SIM800_RX, SIM800_TX);
  sendAtCommand("AT");
  sendAtCommand("AT+CPIN?");
  sendAtCommand("AT+CSQ");
  sendAtCommand("AT+CREG?");
  addLog("INFO", "Setup complete");
}

void loop() {
  while (gpsSerial.available()) gps.encode(gpsSerial.read());
  processSerialCommands();

  if (vibTriggered) {
    vibTriggered = false;
    if (millis() - lastAlertMillis < ALERT_COOLDOWN_MS) {
      addLog("INFO", "Trigger ignored: cooldown active"); return;
    }
    addLog("ALERT", "Vibration trigger detected - starting alert sequence");
    double lat = 0, lng = 0;
    bool haveFix = getGpsLocation(lat, lng);
    String msg = haveFix
      ? "Accident detected! My location:\nhttps://maps.google.com/?q=" + String(lat, 6) + "," + String(lng, 6)
      : "Accident detected! GPS fix not available.";
    sendSMSAll(msg);
    callPrimary();
    lastAlertMillis = millis();
    addLog("ALERT", "Alert sequence finished");
  }

  if (sim800.available()) {
    String t = "";
    while (sim800.available()) t += (char)sim800.read();
    t.trim();
    if (t.length()) addLog("SIM:ASYNC", t);
  }
}
