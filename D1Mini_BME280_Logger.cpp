#include <Wire.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <LittleFS.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <Adafruit_BMP280.h>
#include <RTClib.h>
#include <time.h>


////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
//   Project            :   BME280 / BMP280 environmental Logger
//
//   Description        :   Using a BME280 or BMP280 sensor to record temp/pressure/(humidity) to a local csv file + accurate time stamp
//                      :   All hosted on a D1-Mini
//   Git REPO           :   https://github.com/georgelza/WeatherLogger.git
//
//   Package            :   D1Mini_BME280_Logger.cpp
//   Version            :   0.17.3.2
//   File               :   D1Mini_BME280_Logger.cpp
//   Created            :   28 Dec 2026
//   Revised            :   30 Dec 2026 @ 14:31
//
//   Description        :   will be 4 x AA battery powered (2x2 series pack).
//                      :   uses 2 x MTS-102 latching toggle switches: SW1 = Main Power (ON/OFF), SW2 = Mode (Logger Only / Logger + Wi-Fi) on D6.
//                      :   LED on D5 (with 1 kΩ resistor): OFF = Power Off, Solid ON = Mode 0 (Logger Only), Flashing (500 ms) = Mode 1 (Logger + Wi-Fi + Web UI).
//                      :   Exception LED: internal LittleFS storage usage >= 90% -> warning logged and LED flashes at 250 ms (overrides mode LED).
//                      :   supports configurable sensor_type (BMP280 or BME280) with tailored CSV headers and log lines.
//                      :   includes configurable utc_offset_hours (default +2 for SAST/GMT+2) in /config.ini.
//                      :   Always auto-syncs system clock from DS3231 RTC on boot (if year >= 2025) regardless of OSF/lostPower flag.
//                      :   Configurable rtc_sync_every (default 60 readings; 0 = boot-only) to periodically re-sync ESP8266 clock from RTC.
//                      :   v0.17.1: CSV file creation now requires valid RTC/system time first (no /data_001.csv fallback).
//                      :   v0.17.1: Startup supply-voltage reading logged to system.log (A0 + external 1:1 divider from 5V rail).
//                      :   v0.17.2: RTC discovery log includes DS3231 OSF/lostPower flag + RTC time validity (no coin-cell ADC on DS3231).
//                      :   v0.17.3: altitude_m removed from per-row CSV; pressure-derived altitude logged once at startup (fixed location).
//                      :   v0.17.3.1: storage-space exception handler (threshold configurable via storage_warn_percent on Config tab, default 90%) -> system.log warning + LED 250ms flash.
//                      :   v0.17.3.2: RTC initialized/synced BEFORE boot lines so boot log uses real time; system.log rotated to /system_prev.log on firmware version change.
//                      :   One new CSV file created per boot; auto/manual time sync never renames or changes the active output file.
//                      :   2-tab Web UI: Tab 1 = Measurements & Files (auto-refresh 10s), Tab 2 = Config (no auto-refresh while editing).
//                      :   Save Config always redirects to / and displays confirmation in the status bar.
//                      :   Fixed 0-byte CSV/log downloads by explicitly setting Content-Length before streaming.
//                      :   Filename format shortened to /data_YYYYMMDD_HHMMSS.csv (<= 31 chars for LittleFS).
//                      :   Added FW_VERSION display to the Web UI header.
//                      :   will include a small web interface that can be connected to (via exposed SSID) when it is configured to run as a server
//                      :   or when it is configured to connect to a local SSID as a client.
//
//   Functions/Types:
//       func parseLogLevel()
//       func getLocalEpoch()
//       func getTimestamp()
//       func writeLog()
//       func saveConfig()
//       func loadConfig()
//       func scanI2CBus()
//       func syncTimeFromRtc()
//       func getCsvHeader()
//       func createNewSessionFile()
//       func calculateDewPoint()
//       func readSensor()
//       func logReading()
//       func startWiFi()
//       func stopWiFi()
//       func updateStatusLed()
//       func handleRoot()
//       func handleDownload()
//       func handleDelete()
//       func handleLog()
//       func handleDownloadLog()
//       func handleClearLog()
//       func handleConfig()
//       func handleSaveConfig()
//       func handleSetTime()
//       func setup()
//       func loop()
//
//   License:
//       See <project root>/License.md
//
/////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ===== Firmware Version =====
const char* FW_VERSION  = "0.17.3.2";

// ===== Hardware Pins =====
const uint8_t LED_PIN         = D5; // External status LED (with 1 kΩ resistor to GND)
const uint8_t SWITCH_MODE_PIN = D6; // SW2 (MTS-102): HIGH/Open = Mode 0 (Logger Only), LOW/GND = Mode 1 (Logger + Wi-Fi + Web UI)

// ===== Supply / Battery Voltage Sense on A0 (external divider required) =====
// Hardware: 5V rail -> 100k ohm series -> A0, and A0 -> 100k ohm -> GND (1:1 divider).
// Wemos D1 Mini A0 input full-scale is approximately 3.2 V (internal divider included).
const uint8_t VBAT_SENSE_PIN        = A0;
const float   VBAT_ADC_FULL_SCALE_V = 3.2f;
const float   VBAT_DIVIDER_RATIO    = 2.0f; // 100k top + 100k bottom -> divide by 2

// ===== Default Access Point & Hostname Settings =====
const char* AP_SSID     = "D1-BME280-Logger";
const char* AP_PASS     = "logger4231";
const char* HOSTNAME    = "d1-bme280-logger";
const char* CONFIG_PATH = "/config.ini";
const char* LOG_PATH    = "/system.log";

// ===== Log Levels =====
enum LogLevel {
  LOG_ERROR = 0,
  LOG_INFO  = 1,
  LOG_DEBUG = 2,
  LOG_TRACE = 3
};

// ===== Configurable Parameters (Loaded from /config.ini) =====
unsigned long intervalSec          = 60;
unsigned long rtcSyncEveryReadings = 60;       // Re-sync system clock from RTC every N readings (0 = boot only)
float seaLevelHpa                  = 1013.25;
float utcOffsetHours               = 2.0;      // GMT+2 (SAST). Supports fractional offsets like 5.5 or -4
String sensorType                  = "BME280"; // "BMP280" (0x58) or "BME280" (0x60)
String wifiMode                    = "AP";     // "AP" (Server) or "STA" (Client)
String staSsid                     = "";
String staPass                     = "";
bool i2cScanEnabled                = true;     // 1 = Run I2C scanner + Chip ID check on boot
String logLevelStr                 = "INFO";   // "ERROR", "INFO", "DEBUG", "TRACE"
float storageWarnPercent            = 90.0f;    // LittleFS usage warning threshold (%); config key storage_warn_percent

// ===== Globals =====
Adafruit_BME280 bme;
Adafruit_BMP280 bmp;
RTC_DS3231 rtc;
ESP8266WebServer server(80);

String currentCsvPath              = "";
String detectedSensorName          = "Unknown";
bool rtcSeenOnBus                  = false;
bool sensorSeenOnBus               = false;
unsigned long lastLogMs            = 0;
unsigned long readingsSinceRtcSync = 0;
bool timeSynced                    = false;
bool sensorOk                      = false;
bool rtcOk                         = false;
bool wifiActive                    = false;

// Web UI status bar message
String statusMessage        = "";
unsigned long statusMsgMs   = 0;

String previousFwVersion    = "";  // previous firmware version read from /fw.version at boot

// LED blink globals (OFF = Powered off, Solid ON = Mode 0 Logger Only, Flashing = Mode 1 Wi-Fi + Web UI)
unsigned long lastLedMs     = 0;
bool ledState               = HIGH;

// Exception / storage warning state
const unsigned long LED_WARN_FLASH_MS = 250UL;   // exception warning flash interval
bool storageWarning                   = false;
unsigned long lastStorageCheckMs      = 0;

// Latest sensor readings (for homepage display)
float lastTempC    = NAN;
float lastPressHpa = NAN;
float lastHumPct   = NAN;
float startupAltM  = NAN;  // pressure-derived altitude captured once at startup (location assumed fixed)
float lastDewC     = NAN;

// ------------------------------------------------------------
// Helpers: Operational Logging (/system.log + Serial)
// ------------------------------------------------------------
LogLevel parseLogLevel(String lvl) {
  lvl.toUpperCase();
  if (lvl == "ERROR") return LOG_ERROR;
  if (lvl == "DEBUG") return LOG_DEBUG;
  if (lvl == "TRACE") return LOG_TRACE;
  return LOG_INFO;
}

time_t getLocalEpoch() {
  time_t utcNow = time(nullptr);
  return utcNow + (time_t)(utcOffsetHours * 3600.0f);
}

String getTimestamp() {
  if (timeSynced) {
    time_t localNow = getLocalEpoch();
    struct tm* t = gmtime(&localNow);
    char buf[25];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", t);
    return String(buf);
  }
  return "uptime_" + String(millis() / 1000) + "s";
}

void writeLog(LogLevel level, const String& msg) {
  if (level > parseLogLevel(logLevelStr)) return;

  const char* lvlName = "INFO";
  if (level == LOG_ERROR) lvlName = "ERROR";
  else if (level == LOG_DEBUG) lvlName = "DEBUG";
  else if (level == LOG_TRACE) lvlName = "TRACE";

  String line = "[" + getTimestamp() + "] [" + lvlName + "] " + msg;
  Serial.println(line);

  // Rotate simple log if it grows above ~100 KB
  if (LittleFS.exists(LOG_PATH)) {
    File check = LittleFS.open(LOG_PATH, "r");
    if (check && check.size() > 102400) {
      check.close();
      LittleFS.remove(LOG_PATH);
    } else if (check) {
      check.close();
    }
  }

  File f = LittleFS.open(LOG_PATH, "a");
  if (f) {
    f.println(line);
    f.close();
  }
}

// ------------------------------------------------------------
// Exception handler: internal LittleFS free-space warning
//   >= storageWarnPercent used -> set storageWarning (LED flashes 250 ms) + log warning once
// ------------------------------------------------------------
void checkStorageSpace() {
  FSInfo fs_info;
  if (!LittleFS.info(fs_info) || fs_info.totalBytes == 0) {
    if (!storageWarning) {
      storageWarning = true;
      writeLog(LOG_ERROR, "Storage warning: unable to read LittleFS space info — LED 250 ms warning flash.");
    }
    return;
  }

  float usedPct = (100.0f * (float)fs_info.usedBytes) / (float)fs_info.totalBytes;
  bool warnNow = (usedPct >= storageWarnPercent);

  if (warnNow != storageWarning) {
    if (warnNow) {
      writeLog(LOG_ERROR, "Storage warning: LittleFS " + String(usedPct, 1) + "% used (" +
                          String(fs_info.usedBytes) + "/" + String(fs_info.totalBytes) +
                          " bytes) >= " + String(storageWarnPercent, 1) +
                          "% — LED flashing 250 ms. Download/delete old CSV files to free space.");
    } else {
      writeLog(LOG_INFO, "Storage OK: LittleFS " + String(usedPct, 1) + "% used — warning cleared.");
    }
  }
  storageWarning = warnNow;
}

// ------------------------------------------------------------
// Helpers: Config File (/config.ini)
// ------------------------------------------------------------
void saveConfig() {
  File f = LittleFS.open(CONFIG_PATH, "w");
  if (!f) return;
  f.printf("interval_sec=%lu\n", intervalSec);
  f.printf("rtc_sync_every=%lu\n", rtcSyncEveryReadings);
  f.printf("sea_level_hpa=%.2f\n", seaLevelHpa);
  f.printf("utc_offset_hours=%.2f\n", utcOffsetHours);
  f.printf("sensor_type=%s\n", sensorType.c_str());
  f.printf("wifi_mode=%s\n", wifiMode.c_str());
  f.printf("sta_ssid=%s\n", staSsid.c_str());
  f.printf("sta_pass=%s\n", staPass.c_str());
  f.printf("i2c_scan=%d\n", i2cScanEnabled ? 1 : 0);
  f.printf("log_level=%s\n", logLevelStr.c_str());
  f.printf("storage_warn_percent=%.1f\n", storageWarnPercent);
  f.close();
}

void loadConfig() {
  if (!LittleFS.exists(CONFIG_PATH)) {
    saveConfig();
    return;
  }
  File f = LittleFS.open(CONFIG_PATH, "r");
  if (!f) return;
  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (line.startsWith("#") || line.length() == 0) continue;
    int eq = line.indexOf('=');
    if (eq == -1) continue;
    String key = line.substring(0, eq);
    String val = line.substring(eq + 1);
    key.trim();
    val.trim();

    if (key == "interval_sec") {
      unsigned long v = val.toInt();
      if (v >= 1) intervalSec = v;
    } else if (key == "rtc_sync_every") {
      rtcSyncEveryReadings = (unsigned long)val.toInt();
    } else if (key == "sea_level_hpa") {
      float v = val.toFloat();
      if (v > 800 && v < 1100) seaLevelHpa = v;
    } else if (key == "utc_offset_hours") {
      float v = val.toFloat();
      if (v >= -12.0f && v <= 14.0f) utcOffsetHours = v;
    } else if (key == "sensor_type") {
      val.toUpperCase();
      if (val == "BME280" || val == "BMP280") sensorType = val;
    } else if (key == "wifi_mode") {
      val.toUpperCase();
      if (val == "AP" || val == "STA") wifiMode = val;
    } else if (key == "sta_ssid") {
      staSsid = val;
    } else if (key == "sta_pass") {
      staPass = val;
    } else if (key == "i2c_scan") {
      i2cScanEnabled = (val.toInt() == 1);
    } else if (key == "log_level") {
      val.toUpperCase();
      if (val == "ERROR" || val == "INFO" || val == "DEBUG" || val == "TRACE") {
        logLevelStr = val;
      }
    } else if (key == "storage_warn_percent") {
      float v = val.toFloat();
      if (v >= 1.0f && v <= 99.0f) storageWarnPercent = v;
    }
  }
  f.close();
}

// ------------------------------------------------------------
// Helpers: firmware-version log rotation
//   On firmware version change, keep one previous log as /system_prev.log
// ------------------------------------------------------------
void handleFirmwareVersionLog() {
  const char* verPath = "/fw.version";
  previousFwVersion = "";
  if (LittleFS.exists(verPath)) {
    File vf = LittleFS.open(verPath, "r");
    if (vf) {
      previousFwVersion = vf.readString();
      vf.close();
      previousFwVersion.trim();
    }
  }
  // Migration: no /fw.version yet (older firmware) but an existing system.log -> rotate it once
  if (previousFwVersion.length() == 0 && LittleFS.exists(LOG_PATH)) {
    previousFwVersion = "older";
  }
  if (previousFwVersion.length() > 0 && previousFwVersion != String(FW_VERSION)) {
    if (LittleFS.exists("/system_prev.log")) {
      LittleFS.remove("/system_prev.log");
    }
    if (LittleFS.exists(LOG_PATH)) {
      LittleFS.rename(LOG_PATH, "/system_prev.log");
    }
  }
  File wf = LittleFS.open(verPath, "w");
  if (wf) {
    wf.println(FW_VERSION);
    wf.close();
  }
}

// ------------------------------------------------------------
// Helpers: I2C Scanner + DS3231 / BME280 / BMP280 Verification
// ------------------------------------------------------------
void scanI2CBus() {
  rtcSeenOnBus    = false;
  sensorSeenOnBus = false;

  writeLog(LOG_INFO, "--- I2C Bus Scanner Start ---");
  byte count = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      char buf[96];
      snprintf(buf, sizeof(buf), "Found I2C device at 0x%02X", addr);
      String msg = String(buf);

      if (addr == 0x68) {
        rtcSeenOnBus = true;
        msg += " (DS3231 RTC confirmed on bus)";
      } else if (addr == 0x76 || addr == 0x77) {
        sensorSeenOnBus = true;
        Wire.beginTransmission(addr);
        Wire.write(0xD0); // Chip ID register
        Wire.endTransmission();
        Wire.requestFrom(addr, (uint8_t)1);
        if (Wire.available()) {
          byte chipId = Wire.read();
          char idBuf[64];
          if (chipId == 0x60) {
            detectedSensorName = "BME280 (0x60)";
            snprintf(idBuf, sizeof(idBuf), " -> Chip ID 0x%02X (BME280 - has humidity)", chipId);
          } else if (chipId == 0x58) {
            detectedSensorName = "BMP280 (0x58)";
            snprintf(idBuf, sizeof(idBuf), " -> Chip ID 0x%02X (BMP280 - NO humidity)", chipId);
          } else {
            detectedSensorName = "Unknown (0x" + String(chipId, HEX) + ")";
            snprintf(idBuf, sizeof(idBuf), " -> Chip ID 0x%02X (Unknown)", chipId);
          }
          msg += String(idBuf);
        }
      }
      writeLog(LOG_INFO, msg);
      count++;
    }
  }

  // Summary cross-check between DS3231 RTC and BME280/BMP280
  if (count == 0) {
    writeLog(LOG_ERROR, "No I2C devices found! Check shared D1/SCL, D2/SDA, 3V3, and GND rails.");
  } else {
    writeLog(LOG_INFO, "I2C Check -> RTC (0x68): " + String(rtcSeenOnBus ? "SEEN" : "MISSING") +
                       " | Sensor (0x76/0x77): " + String(sensorSeenOnBus ? "SEEN" : "MISSING"));
    if (rtcSeenOnBus && !sensorSeenOnBus) {
      writeLog(LOG_ERROR, "RTC responds on I2C bus, so D1/D2/rails work. Check sensor jumper wires or solder joints.");
    } else if (!rtcSeenOnBus && sensorSeenOnBus) {
      writeLog(LOG_ERROR, "Sensor responds on I2C bus, so D1/D2/rails work. Check DS3231 RTC jumper wires or coin cell.");
    }
  }

  writeLog(LOG_INFO, "--- I2C Bus Scanner End ---");
}

// ------------------------------------------------------------
// Helpers: Sync ESP8266 System Clock from DS3231 RTC
//          (Never renames or changes currentCsvPath)
// ------------------------------------------------------------
bool syncTimeFromRtc(const char* reason) {
  if (!rtcOk) return false;

  DateTime now = rtc.now();
  char rtcBuf[32];
  snprintf(rtcBuf, sizeof(rtcBuf), "%04d-%02d-%02d %02d:%02d:%02d",
           now.year(), now.month(), now.day(),
           now.hour(), now.minute(), now.second());

  if (now.year() < 2025) {
    writeLog(LOG_ERROR, "RTC sync (" + String(reason) + ") skipped: invalid RTC date (" + String(rtcBuf) + "). Click 'Sync Time' in Web UI.");
    return false;
  }

  struct timeval tv = { (time_t)now.unixtime(), 0 };
  settimeofday(&tv, nullptr);
  timeSynced = true;
  readingsSinceRtcSync = 0;

  if (rtc.lostPower()) {
    writeLog(LOG_INFO, "RTC sync (" + String(reason) + ") loaded " + getTimestamp() + " (NOTE: DS3231 OSF/lostPower flag was set — check CR2032 cell).");
  } else {
    writeLog(LOG_INFO, "RTC sync (" + String(reason) + ") OK -> local: " + getTimestamp() + " (raw UTC: " + String(rtcBuf) + ")");
  }
  return true;
}

// ------------------------------------------------------------
// Helpers: Session CSV Naming & Header per Sensor Type
//          (Called once per boot)
// ------------------------------------------------------------
String getCsvHeader() {
  if (sensorType == "BME280") {
    return "timestamp,temp_c,pressure_hpa,humidity_pct,dew_point_c";
  }
  return "timestamp,temp_c,pressure_hpa";
}

String createNewSessionFile() {
  // Always require a valid RTC/system time BEFORE creating the CSV file handle.
  // No /data_001.csv fallback: records must never be written with uptime/unknown timestamps.
  if (!timeSynced) {
    writeLog(LOG_ERROR, "CSV not created: RTC time is not valid yet. Set/sync time first.");
    return "";
  }

  time_t localNow = getLocalEpoch();
  struct tm* t = gmtime(&localNow);
  char buf[32];
  strftime(buf, sizeof(buf), "/data_%Y%m%d_%H%M%S.csv", t);
  File f = LittleFS.open(buf, "w");
  if (f) {
    f.println(getCsvHeader());
    f.close();
    writeLog(LOG_INFO, "Created CSV (" + sensorType + "): " + String(buf));
    return String(buf);
  }
  writeLog(LOG_ERROR, "Failed to create CSV: " + String(buf));
  return "";
}

// ------------------------------------------------------------
// Helpers: BME280 / BMP280 Reading & CSV Logging
// ------------------------------------------------------------
float calculateDewPoint(float tempC, float humidityPct) {
  if (isnan(tempC) || isnan(humidityPct) || humidityPct <= 0.0f) return NAN;
  const float a = 17.625;
  const float b = 243.04;
  float alpha = log(humidityPct / 100.0) + ((a * tempC) / (b + tempC));
  return (b * alpha) / (a - alpha);
}

// Pressure-derived altitude helper used ONCE at startup.
// NOTE: this is relative pressure altitude; it is not a location/elevation measurement.
float pressureToAltitude(float pressureHpa, float seaLevelHpa) {
  if (isnan(pressureHpa) || pressureHpa <= 0.0f || seaLevelHpa <= 0.0f) return NAN;
  return 44330.0f * (1.0f - pow(pressureHpa / seaLevelHpa, 1.0f / 5.255f));
}

void readSensor() {
  if (!sensorOk) return;
  if (sensorType == "BME280") {
    lastTempC    = bme.readTemperature();
    lastPressHpa = bme.readPressure() / 100.0F;
    lastHumPct   = bme.readHumidity();
    lastDewC     = calculateDewPoint(lastTempC, lastHumPct);
    writeLog(LOG_TRACE, "BME280 read: T=" + String(lastTempC, 2) +
                        " P=" + String(lastPressHpa, 2) +
                        " H=" + String(lastHumPct, 2) +
                        " Dew=" + String(lastDewC, 2));
  } else {
    lastTempC    = bmp.readTemperature();
    lastPressHpa = bmp.readPressure() / 100.0F;
    lastHumPct   = NAN;
    lastDewC     = NAN;
    writeLog(LOG_TRACE, "BMP280 read: T=" + String(lastTempC, 2) +
                        " P=" + String(lastPressHpa, 2));
  }
}

void logReading() {
  // Do not create/write CSV rows until a valid RTC time is available.
  if (currentCsvPath.length() == 0) {
    if (rtcOk && syncTimeFromRtc("retry")) {
      currentCsvPath = createNewSessionFile();
    }
    if (currentCsvPath.length() == 0) {
      writeLog(LOG_ERROR, "Skipping log: RTC time not valid; CSV file not created yet.");
      return;
    }
  }

  if (!sensorOk) {
    writeLog(LOG_ERROR, "Skipping log: " + sensorType + " not initialized.");
    return;
  }

  // Periodic RTC auto-sync every rtcSyncEveryReadings measurements
  if (rtcSyncEveryReadings > 0 && readingsSinceRtcSync >= rtcSyncEveryReadings) {
    syncTimeFromRtc("periodic");
  }

  readSensor();
  readingsSinceRtcSync++;

  String line;
  if (sensorType == "BME280") {
    line = getTimestamp() + "," +
           String(lastTempC, 2) + "," +
           String(lastPressHpa, 2) + "," +
           String(lastHumPct, 2) + "," +
           String(lastDewC, 2);
  } else {
    line = getTimestamp() + "," +
           String(lastTempC, 2) + "," +
           String(lastPressHpa, 2);
  }

  File f = LittleFS.open(currentCsvPath, "a");
  if (f) {
    f.println(line);
    f.close();
    writeLog(LOG_DEBUG, sensorType + " CSV append [" + currentCsvPath + "]: " + line);
  } else {
    writeLog(LOG_ERROR, "Failed to open CSV for append: " + currentCsvPath);
  }
}

// ------------------------------------------------------------
// Helpers: Status LED Indicator
//   Power OFF                    -> LED OFF
//   Mode 0 (Logger Only)         -> Solid ON
//   Mode 1 (Logger + Wi-Fi + UI) -> Flashing (500 ms interval)
// ------------------------------------------------------------
void updateStatusLed() {
  // Exception override: internal disk >=90% used -> fast 250 ms warning flash
  if (storageWarning) {
    if (millis() - lastLedMs >= LED_WARN_FLASH_MS) {
      lastLedMs = millis();
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState);
    }
    return;
  }

  if (!wifiActive) {
    if (ledState != HIGH) {
      ledState = HIGH;
      digitalWrite(LED_PIN, HIGH);
    }
    return;
  }

  if (millis() - lastLedMs >= 500) {
    lastLedMs = millis();
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState);
  }
}

// ------------------------------------------------------------
// Helpers: Wi-Fi Power & Mode Management
// ------------------------------------------------------------
void startWiFi() {
  WiFi.forceSleepWake();
  delay(1);

  if (wifiMode == "STA" && staSsid.length() > 0) {
    WiFi.mode(WIFI_STA);
    WiFi.hostname(HOSTNAME);
    WiFi.begin(staSsid.c_str(), staPass.c_str());
    writeLog(LOG_INFO, "Connecting STA Wi-Fi: " + staSsid + " (hostname: " + String(HOSTNAME) + ")");
    unsigned long startMs = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startMs < 15000) {
      delay(500);
    }
    if (WiFi.status() == WL_CONNECTED) {
      wifiActive = true;
      server.begin();
      writeLog(LOG_INFO, "STA Connected. IP: " + WiFi.localIP().toString());
      return;
    }
    writeLog(LOG_ERROR, "STA connection failed; falling back to AP mode.");
  }

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  wifiActive = true;
  server.begin();
  writeLog(LOG_INFO, "AP Mode Active. SSID: " + String(AP_SSID) + " IP: " + WiFi.softAPIP().toString());
}

void stopWiFi() {
  server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  WiFi.forceSleepBegin();
  delay(1);
  wifiActive = false;
  ledState = HIGH;
  digitalWrite(LED_PIN, HIGH);
  writeLog(LOG_INFO, "Wi-Fi disabled (Mode 0: Logger-Only low power).");
}

// ------------------------------------------------------------
// Web Server Routes
// ------------------------------------------------------------
void handleRoot() {
  String activeTab = (server.hasArg("tab") && server.arg("tab") == "config") ? "config" : "live";
  readSensor();

  FSInfo fs_info;
  LittleFS.info(fs_info);
  unsigned long usedKB  = fs_info.usedBytes / 1024;
  unsigned long totalKB = fs_info.totalBytes / 1024;
  String activeIp = (WiFi.getMode() == WIFI_STA && WiFi.status() == WL_CONNECTED)
                    ? WiFi.localIP().toString()
                    : WiFi.softAPIP().toString();
  String activeModeLabel = (WiFi.getMode() == WIFI_STA && WiFi.status() == WL_CONNECTED)
                           ? "Client (STA) - " + staSsid
                           : "Server (AP) - " + String(AP_SSID);

  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  if (activeTab == "live") {
    html += "<meta http-equiv='refresh' content='10;url=/?tab=live'>";
  }
  html += "<title>" + sensorType + " Logger v" + String(FW_VERSION) + "</title>";
  html += "<style>body{font-family:sans-serif;max-width:620px;margin:16px auto;padding:0 12px;color:#111;}";
  html += ".ver{font-size:13px;font-weight:normal;color:#64748b;margin-left:6px;}";
  html += ".tabs{display:flex;gap:6px;border-bottom:2px solid #e2e8f0;margin:12px 0 14px;}";
  html += ".tab{padding:8px 16px;text-decoration:none;color:#475569;font-weight:bold;font-size:14px;border-radius:6px 6px 0 0;background:#f1f5f9;}";
  html += ".tab.active{background:#1a73e8;color:#fff;}";
  html += ".status{background:#d1fae5;color:#065f46;padding:8px 12px;border-radius:4px;margin:8px 0;font-size:13px;}";
  html += ".cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(110px,1fr));gap:8px;margin:12px 0;}";
  html += ".card{background:#f1f5f9;border-radius:6px;padding:10px;text-align:center;}";
  html += ".val{font-size:19px;font-weight:bold;color:#0f172a;}.lbl{font-size:12px;color:#475569;}";
  html += "button,a.btn{display:inline-block;padding:6px 12px;margin:2px;background:#1a73e8;color:#fff;text-decoration:none;border:none;border-radius:4px;cursor:pointer;font-size:13px;}";
  html += "button.share{background:#188038;}a.danger{background:#d93025;}";
  html += "input,select{width:100%;box-sizing:border-box;padding:6px;margin:4px 0 10px;}";
  html += "table{width:100%;border-collapse:collapse;margin-top:8px;}td,th{border-bottom:1px solid #ddd;padding:6px;text-align:left;font-size:13px;}</style></head><body>";

  html += "<h2>D1 Mini " + sensorType + " Logger <span class='ver'>v" + String(FW_VERSION) + "</span></h2>";

  // Tab Bar
  html += "<div class='tabs'>";
  html += "<a class='tab" + String(activeTab == "live" ? " active" : "") + "' href='/?tab=live'>Measurements</a>";
  html += "<a class='tab" + String(activeTab == "config" ? " active" : "") + "' href='/?tab=config'>Config</a>";
  html += "</div>";

  // Status Bar
  if (statusMessage.length() > 0 && millis() - statusMsgMs < 15000) {
    html += "<div class='status'>" + statusMessage + "</div>";
  } else {
    statusMessage = "";
  }

  if (activeTab == "live") {
    // ===== TAB 1: MEASUREMENTS & FILES =====
    html += "<div class='cards'>";
    html += "<div class='card'><div class='val'>" + (sensorOk ? String(lastTempC, 1) + " &deg;C" : "--") + "</div><div class='lbl'>Temperature</div></div>";
    html += "<div class='card'><div class='val'>" + (sensorOk ? String(lastPressHpa, 1) + " hPa" : "--") + "</div><div class='lbl'>Pressure</div></div>";
    html += "<div class='card'><div class='val'>" + (sensorOk ? String(startupAltM, 1) + " m" : "--") + "</div><div class='lbl'>Altitude (startup)</div></div>";
    if (sensorType == "BME280") {
      html += "<div class='card'><div class='val'>" + (sensorOk ? String(lastHumPct, 1) + " %" : "--") + "</div><div class='lbl'>Humidity</div></div>";
      html += "<div class='card'><div class='val'>" + (sensorOk && !isnan(lastDewC) ? String(lastDewC, 1) + " &deg;C" : "--") + "</div><div class='lbl'>Dew Point</div></div>";
    }
    html += "</div>";

    html += "<p><b>Configured:</b> " + sensorType + " | <b>Detected:</b> " + detectedSensorName + " | <b>RTC:</b> " + String(rtcOk ? "OK (0x68)" : "Not Found") + "</p>";
    html += "<p><b>Wi-Fi:</b> " + activeModeLabel + " (<code>" + activeIp + "</code>)</p>";
    html += "<p><b>Active File:</b> <code>" + (currentCsvPath.length() ? currentCsvPath : String("(waiting for valid RTC time)")) + "</code></p>";
    html += "<p><b>Storage:</b> " + String(usedKB) + " KB / " + String(totalKB) + " KB used</p>";
    html += "<p><b>Clock (UTC" + String(utcOffsetHours >= 0 ? "+" : "") + String(utcOffsetHours, 1) + "):</b> " + getTimestamp() +
            " <span class='ver'>(RTC auto-sync: " + String(rtcSyncEveryReadings == 0 ? "boot only" : "every " + String(rtcSyncEveryReadings) + " readings, " + String(readingsSinceRtcSync) + " since last") + ")</span></p>";
    html += "<button onclick='syncTime()'>Sync Time (Sets RTC)</button> ";
    html += "<a class='btn' href='/log'>View system.log</a> ";
    html += "<a class='btn' href='/downloadlog'>Download system.log</a> ";
    html += "<a class='btn danger' href='/clearlog' onclick=\"return confirm('Clear system.log?')\">Clear Log</a>";

    html += "<hr><h3>Stored CSV Files</h3><table><tr><th>File</th><th>Size</th><th>Action</th></tr>";
    Dir dir = LittleFS.openDir("/");
    while (dir.next()) {
      String fname = dir.fileName();
      if (!fname.endsWith(".csv")) continue;
      String fullPath = fname.startsWith("/") ? fname : "/" + fname;
      html += "<tr><td>" + fullPath + "</td><td>" + String(dir.fileSize()) + " B</td><td>";
      html += "<button class='share' onclick=\"shareFile('" + fullPath + "')\">Share</button>";
      html += "<a class='btn' href='/download?file=" + fullPath + "'>Download</a>";
      if (fullPath != currentCsvPath) {
        html += "<a class='btn danger' href='/delete?file=" + fullPath + "' onclick=\"return confirm('Delete " + fullPath + "?')\">Del</a>";
      }
      html += "</td></tr>";
    }
    html += "</table>";

    html += "<script>";
    html += "function syncTime(){fetch('/settime?epoch='+Math.floor(Date.now()/1000)).then(()=>location.reload());}";
    html += "async function shareFile(path){";
    html += "const res=await fetch('/download?file='+encodeURIComponent(path));";
    html += "const blob=await res.blob();";
    html += "const name=path.replace('/','');";
    html += "const file=new File([blob],name,{type:'text/csv'});";
    html += "if(navigator.canShare&&navigator.canShare({files:[file]})){";
    html += "await navigator.share({files:[file],title:name});";
    html += "}else{window.location.href='/download?file='+encodeURIComponent(path);}";
    html += "}";
    html += "</script>";
  } else {
    // ===== TAB 2: CONFIGURATION =====
    html += "<h3>Configuration (<a href='/config'>view raw</a>)</h3>";
    html += "<form method='POST' action='/saveconfig'>";
    html += "Sensor Type: <select name='sensor_type'>";
    html += "<option value='BMP280'" + String(sensorType == "BMP280" ? " selected" : "") + ">BMP280 (Temp, Pressure, Altitude - 0x58)</option>";
    html += "<option value='BME280'" + String(sensorType == "BME280" ? " selected" : "") + ">BME280 (Temp, Pressure, Humidity, Alt, Dew - 0x60)</option>";
    html += "</select>";
    html += "Interval (seconds): <input type='number' name='interval_sec' min='1' value='" + String(intervalSec) + "'>";
    html += "Auto-Sync RTC Every N Readings (0 = boot only): <input type='number' name='rtc_sync_every' min='0' value='" + String(rtcSyncEveryReadings) + "'>";
    html += "UTC/GMT Offset (hours, e.g. 2 for GMT+2): <input type='number' step='0.5' min='-12' max='14' name='utc_offset_hours' value='" + String(utcOffsetHours, 1) + "'>";
    html += "Sea Level Pressure (hPa): <input type='text' name='sea_level_hpa' value='" + String(seaLevelHpa, 2) + "'>";
    html += "I2C Scanner on Boot: <select name='i2c_scan'>";
    html += "<option value='1'" + String(i2cScanEnabled ? " selected" : "") + ">Enabled</option>";
    html += "<option value='0'" + String(!i2cScanEnabled ? " selected" : "") + ">Disabled</option>";
    html += "</select>";
    html += "Storage Warning Threshold (% used, 1-99): <input type='number' step='0.5' min='1' max='99' name='storage_warn_percent' value='" + String(storageWarnPercent, 1) + "'>";
    html += "Log Level (/system.log): <select name='log_level'>";
    html += "<option value='ERROR'" + String(logLevelStr == "ERROR" ? " selected" : "") + ">ERROR</option>";
    html += "<option value='INFO'" + String(logLevelStr == "INFO" ? " selected" : "") + ">INFO</option>";
    html += "<option value='DEBUG'" + String(logLevelStr == "DEBUG" ? " selected" : "") + ">DEBUG</option>";
    html += "<option value='TRACE'" + String(logLevelStr == "TRACE" ? " selected" : "") + ">TRACE</option>";
    html += "</select>";
    html += "Wi-Fi Mode: <select name='wifi_mode'>";
    html += "<option value='AP'" + String(wifiMode == "AP" ? " selected" : "") + ">Server (Broadcast AP: D1-BME280-Logger)</option>";
    html += "<option value='STA'" + String(wifiMode == "STA" ? " selected" : "") + ">Client (Connect to Router SSID)</option>";
    html += "</select>";
    html += "Client Wi-Fi SSID: <input type='text' name='sta_ssid' value='" + staSsid + "'>";
    html += "Client Wi-Fi Password: <input type='password' name='sta_pass' value='" + staPass + "'>";
    html += "<button type='submit'>Save Config</button></form>";
  }

  html += "</body></html>";
  server.send(200, "text/html", html);
}

void handleDownload() {
  if (!server.hasArg("file")) {
    server.send(400, "text/plain", "Missing file parameter");
    return;
  }
  String path = server.arg("file");
  if (!path.startsWith("/")) path = "/" + path;
  if (!LittleFS.exists(path)) {
    server.send(404, "text/plain", "File not found");
    return;
  }
  File f = LittleFS.open(path, "r");
  if (!f) {
    server.send(500, "text/plain", "Failed to open file");
    return;
  }
  String fname = path.substring(1);
  server.sendHeader("Content-Disposition", "attachment; filename=\"" + fname + "\"");
  server.sendHeader("Connection", "close");
  server.setContentLength(f.size());
  server.send(200, "text/csv", "");
  WiFiClient client = server.client();
  uint8_t buf[512];
  while (f.available()) {
    size_t n = f.read(buf, sizeof(buf));
    if (n > 0) client.write(buf, n);
  }
  f.close();
}

void handleDelete() {
  if (!server.hasArg("file")) {
    server.send(400, "text/plain", "Missing file parameter");
    return;
  }
  String path = server.arg("file");
  if (path != currentCsvPath && LittleFS.exists(path)) {
    LittleFS.remove(path);
    writeLog(LOG_INFO, "Deleted CSV file: " + path);
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleLog() {
  if (!LittleFS.exists(LOG_PATH)) {
    server.send(200, "text/plain", "(system.log is empty)");
    return;
  }
  File f = LittleFS.open(LOG_PATH, "r");
  server.streamFile(f, "text/plain");
  f.close();
}

void handleDownloadLog() {
  if (!LittleFS.exists(LOG_PATH)) {
    server.send(404, "text/plain", "system.log not found");
    return;
  }
  File f = LittleFS.open(LOG_PATH, "r");
  if (!f) {
    server.send(500, "text/plain", "Failed to open system.log");
    return;
  }
  server.sendHeader("Content-Disposition", "attachment; filename=\"system.log\"");
  server.sendHeader("Connection", "close");
  server.setContentLength(f.size());
  server.send(200, "text/plain", "");
  WiFiClient client = server.client();
  uint8_t buf[512];
  while (f.available()) {
    size_t n = f.read(buf, sizeof(buf));
    if (n > 0) client.write(buf, n);
  }
  f.close();
}

void handleClearLog() {
  LittleFS.remove(LOG_PATH);
  writeLog(LOG_INFO, "system.log cleared by user.");
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleConfig() {
  if (!LittleFS.exists(CONFIG_PATH)) {
    server.send(404, "text/plain", "config.ini not found");
    return;
  }
  File f = LittleFS.open(CONFIG_PATH, "r");
  server.streamFile(f, "text/plain");
  f.close();
}

void handleSaveConfig() {
  String oldSensor = sensorType;
  String oldMode   = wifiMode;
  String oldSsid   = staSsid;
  String oldPass   = staPass;

  if (server.hasArg("sensor_type")) {
    String s = server.arg("sensor_type");
    s.toUpperCase();
    if (s == "BME280" || s == "BMP280") sensorType = s;
  }
  if (server.hasArg("interval_sec")) {
    unsigned long v = server.arg("interval_sec").toInt();
    if (v >= 1) intervalSec = v;
  }
  if (server.hasArg("rtc_sync_every")) {
    rtcSyncEveryReadings = (unsigned long)server.arg("rtc_sync_every").toInt();
  }
  if (server.hasArg("utc_offset_hours")) {
    float v = server.arg("utc_offset_hours").toFloat();
    if (v >= -12.0f && v <= 14.0f) utcOffsetHours = v;
  }
  if (server.hasArg("sea_level_hpa")) {
    float v = server.arg("sea_level_hpa").toFloat();
    if (v > 800 && v < 1100) seaLevelHpa = v;
  }
  if (server.hasArg("i2c_scan")) {
    i2cScanEnabled = (server.arg("i2c_scan").toInt() == 1);
  }
  if (server.hasArg("log_level")) {
    String l = server.arg("log_level");
    l.toUpperCase();
    if (l == "ERROR" || l == "INFO" || l == "DEBUG" || l == "TRACE") logLevelStr = l;
  }
  if (server.hasArg("storage_warn_percent")) {
    float v = server.arg("storage_warn_percent").toFloat();
    if (v >= 1.0f && v <= 99.0f) storageWarnPercent = v;
  }
  if (server.hasArg("wifi_mode")) {
    String m = server.arg("wifi_mode");
    m.toUpperCase();
    if (m == "AP" || m == "STA") wifiMode = m;
  }
  if (server.hasArg("sta_ssid")) staSsid = server.arg("sta_ssid");
  if (server.hasArg("sta_pass")) staPass = server.arg("sta_pass");

  saveConfig();
  checkStorageSpace();
  writeLog(LOG_INFO, "Configuration updated via Web UI.");

  bool needsRestart = (sensorType != oldSensor || wifiMode != oldMode || staSsid != oldSsid || staPass != oldPass);
  if (needsRestart) {
    statusMessage = "Config saved. Restarting to apply sensor / Wi-Fi change...";
    statusMsgMs   = millis();
    server.sendHeader("Location", "/?tab=live");
    server.send(303);
    delay(800);
    ESP.restart();
  } else {
    statusMessage = "Config saved.";
    statusMsgMs   = millis();
    server.sendHeader("Location", "/?tab=live");
    server.send(303);
  }
}

void handleSetTime() {
  if (server.hasArg("epoch")) {
    time_t epoch = (time_t)server.arg("epoch").toInt();
    struct timeval tv = { epoch, 0 };
    settimeofday(&tv, nullptr);
    timeSynced = true;
    readingsSinceRtcSync = 0;

    if (rtcOk) {
      rtc.adjust(DateTime((uint32_t)epoch));
    }
    if (currentCsvPath.length() == 0) {
      currentCsvPath = createNewSessionFile();
    }
    writeLog(LOG_INFO, "Time synced from client (local UTC" + String(utcOffsetHours >= 0 ? "+" : "") + String(utcOffsetHours, 1) + "): " + getTimestamp() + " (active CSV: " + (currentCsvPath.length() ? currentCsvPath : String("not created")) + ")");
  }
  server.send(200, "text/plain", "OK");
}

// ------------------------------------------------------------
// Helpers: Supply / Battery Voltage Measurement (A0)
// ------------------------------------------------------------
float readSupplyVoltage() {
  uint32_t total = 0;
  for (int i = 0; i < 16; i++) {
    total += analogRead(VBAT_SENSE_PIN);
    delay(2);
  }
  float adcAvg = total / 16.0f;
  float a0V = adcAvg * VBAT_ADC_FULL_SCALE_V / 1024.0f;
  return a0V * VBAT_DIVIDER_RATIO;
}

// ------------------------------------------------------------
// Setup & Loop
// ------------------------------------------------------------
void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH); // Start solid ON
  pinMode(SWITCH_MODE_PIN, INPUT_PULLUP);

  Serial.begin(115200);
  delay(200);
  Wire.begin(D2, D1); // SDA=D2, SCL=D1

  if (!LittleFS.begin()) {
    Serial.println("LittleFS mount failed");
  }
  loadConfig();
  handleFirmwareVersionLog();

  // Initialize DS3231 RTC FIRST and sync system clock so all boot log lines get real date/time timestamps
  rtcOk = rtc.begin();
  bool rtcLostAtBoot = false;
  bool rtcTimeValidAtBoot = false;
  if (rtcOk) {
    rtcLostAtBoot = rtc.lostPower();
    rtcTimeValidAtBoot = (rtc.now().year() >= 2025);
    syncTimeFromRtc("boot");
  }

  writeLog(LOG_INFO, "=== Booting D1 Mini " + sensorType + " Logger v" + String(FW_VERSION) + " ===");
  if (previousFwVersion.length() > 0 && previousFwVersion != String(FW_VERSION)) {
    writeLog(LOG_INFO, "Firmware updated: v" + previousFwVersion + " -> v" + String(FW_VERSION) + " (previous system.log kept as /system_prev.log)");
  }
  checkStorageSpace();

  if (i2cScanEnabled) {
    scanI2CBus();
  }

  if (rtcOk) {
    writeLog(LOG_INFO, "RTC confirmed: DS3231 at 0x68 | OSF/lostPower flag=" +
                       String(rtcLostAtBoot ? "SET (coin cell weak/removed)" : "clear") +
                       " | RTC time=" + String(rtcTimeValidAtBoot ? "valid" : "INVALID (<2025)") +
                       " | coin-cell voltage: not measurable by DS3231 (measure CR2032 directly)");
  } else {
    writeLog(LOG_ERROR, "DS3231 RTC not found! Check wiring (D1=SCL, D2=SDA, 3V3, GND).");
  }

  // Log supply/battery voltage at every startup (requires external A0 1:1 divider).
  float startupSupplyV = readSupplyVoltage();
  writeLog(LOG_INFO, "Startup supply voltage (5V pin / A0 divider): " + String(startupSupplyV, 2) + " V");

  // Create one new CSV file per boot ONLY after RTC/system time is valid.
  // If time is invalid, defer file creation until Sync Time (or RTC retry) succeeds.
  currentCsvPath = "";
  if (timeSynced) {
    currentCsvPath = createNewSessionFile();
  } else {
    writeLog(LOG_ERROR, "RTC time not valid at boot: CSV creation deferred. Click 'Sync Time (Sets RTC)' or fix RTC/CR2032.");
  }

  // Initialize configured sensor (BMP280 or BME280)
  if (sensorType == "BME280") {
    sensorOk = bme.begin(0x76);
    if (!sensorOk) sensorOk = bme.begin(0x77);
  } else {
    sensorOk = bmp.begin(0x76);
    if (!sensorOk) sensorOk = bmp.begin(0x77);
  }

  if (!sensorOk) {
    writeLog(LOG_ERROR, sensorType + " failed to initialize! Detected on bus: " + detectedSensorName +
                        ". Check sensor_type in /config.ini or wiring (D1=SCL, D2=SDA, 3V3, GND).");
  } else {
    writeLog(LOG_INFO, sensorType + " initialized OK (detected: " + detectedSensorName + ")");
  }

  // Compute pressure-derived altitude ONCE at startup (location assumed fixed).
  if (sensorOk) {
    readSensor();
    startupAltM = pressureToAltitude(lastPressHpa, seaLevelHpa);
    writeLog(LOG_INFO, "Startup altitude (pressure-derived, fixed location): " + String(startupAltM, 2) +
                       " m (sea_level_hpa=" + String(seaLevelHpa, 2) + " hPa)");
  } else {
    startupAltM = NAN;
  }

  // Register HTTP routes
  server.on("/", handleRoot);
  server.on("/download", handleDownload);
  server.on("/delete", handleDelete);
  server.on("/log", handleLog);
  server.on("/downloadlog", handleDownloadLog);
  server.on("/clearlog", handleClearLog);
  server.on("/config", handleConfig);
  server.on("/saveconfig", HTTP_POST, handleSaveConfig);
  server.on("/settime", handleSetTime);

  // Read SW2 (MTS-102) on D6 directly:
  //   HIGH / Open = Mode 0 (Logger Only, Wi-Fi OFF, LED Solid ON)
  //   LOW  / GND  = Mode 1 (Logger + Wi-Fi + HTTP, LED Flashing)
  if (digitalRead(SWITCH_MODE_PIN) == LOW) {
    startWiFi();
  } else {
    stopWiFi();
  }

  logReading();
  lastLogMs = millis();
}

void loop() {
  // Pure hardware mode reading via SW2 (MTS-102) on D6
  bool wantWiFi = (digitalRead(SWITCH_MODE_PIN) == LOW);
  if (wantWiFi && !wifiActive) {
    startWiFi();
  } else if (!wantWiFi && wifiActive) {
    stopWiFi();
  }

  if (wifiActive) {
    server.handleClient();
  }

  if (millis() - lastStorageCheckMs >= 1000UL) {
    lastStorageCheckMs = millis();
    checkStorageSpace();
  }

  updateStatusLed();

  if (millis() - lastLogMs >= (intervalSec * 1000UL)) {
    lastLogMs = millis();
    logReading();
  }
}