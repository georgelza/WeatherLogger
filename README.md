# D1 Mini BME280 / BMP280 Environmental Data Logger

A compact, battery-powered environmental data logger built around a **Wemos D1 Mini (ESP8266)**, **DS3231 I2C RTC**, and a **BME280** (or **BMP280**) sensor. Logs timestamped readings to local LittleFS CSV files and provides an on-demand Wi-Fi Web UI for downloading/sharing data, viewing logs, syncing the RTC, and configuring settings.

## Hardware & Wiring

| Component | Connection | Notes |
| --- | --- | --- |
| **Power (4× AA pack)** | `+` → SW1 → D1 Mini `5V`; `−` → `GND` rail | 2×2 series pack (~105 mm long) with both `+` and `−` exiting the top; bottom lid holds a row-to-row bridge strip. |
| **SW1 (MTS-102)** | Battery `+` ↔ D1 Mini `5V` | Main Power ON/OFF toggle (off-board). |
| **SW2 (MTS-102)** | Center → `GND` rail, Outer → D1 Mini `D6` | Mode select (`INPUT_PULLUP`). Open/`HIGH` = Mode 0 (Logger Only), `LOW` = Mode 1 (Logger + Wi-Fi + Web UI). |
| **Status LED** | `D5` → `1 kΩ` resistor → LED Anode, Cathode → `GND` | OFF = Powered off, Solid ON = Mode 0, Flashing (500 ms) = Mode 1. |
| **DS3231 RTC** | `VCC`→`3V3`, `GND`→`GND`, `SCL`→`D1`, `SDA`→`D2` | Requires a good CR2032 coin cell to retain UTC time across power cycles. |
| **BME280 / BMP280** | `VCC`→`3V3`, `GND`→`GND`, `SCL`→`D1`, `SDA`→`D2` | Supports `BME280` (`0x60`) and `BMP280` (`0x58`). Mount at the end away from the ESP8266 with enclosure vents. |

### Veroboard Layout Notes
- Mount all components on the **non-copper side** and solder on the copper strip side.
- Assign 4 continuous vertical copper strips along one edge as shared bus rails: **`3V3`**, **`GND`**, **`SCL` (`D1`)**, and **`SDA` (`D2`)**.
- Stack components inline: **Wemos D1 Mini** (top) → **DS3231 RTC** (middle) → **BME280** (bottom).
- Cut the copper strips cleanly between the two parallel pin rows of the Wemos D1 Mini using a 3 mm twist drill bit spun by hand.

## Software & Features (v0.17)

- **2-Tab Web UI:**
  - **Measurements (`/?tab=live`):** Live sensor cards, status summary, clock sync, `system.log` actions, and stored CSV files table (auto-refreshes every 10 s).
  - **Config (`/?tab=config`):** All configurable settings and link to raw `/config.ini` (auto-refresh paused while editing).
- **One CSV File Per Boot:** Every power-on creates a single new file (`/data_YYYYMMDD_HHMMSS.csv`, or `/data_001.csv` if the RTC wasn't valid at boot). Manual or automatic time syncs never rename or switch the active output file.
- **Automatic RTC Time Sync:**
  - Always auto-syncs the ESP8266 system clock from the DS3231 RTC on boot (if `year >= 2025`), even if the DS3231 `OSF`/`lostPower()` flag is set.
  - Configurable **`rtc_sync_every`** (default `60` readings; `0` = boot-only) to periodically re-sync the system clock from the RTC.
- **Multi-Sensor Support (`sensor_type`):** Select `BME280` (temperature, pressure, humidity, altitude, dew point) or `BMP280` (temperature, pressure, altitude) in `/config.ini` or the Web UI.
- **I2C Scanner & Verification:** Optional boot-time I2C scan logs detected addresses (`0x68` RTC, `0x76`/`0x77` sensor) and chip ID (`0x60` vs `0x58`).
- **Dual Wi-Fi Modes:**
  - **AP (Server):** Broadcasts `D1-BME280-Logger` (`logger4231`) at `192.168.4.1`.
  - **STA (Client):** Connects to your local Wi-Fi with hostname `d1-bme280-logger`.
- **Endpoints:**
  - `/` (`/?tab=live`, `/?tab=config`) — Web UI dashboard and config tabs.
  - `/download?file=/data_...csv` — Forces file download with explicit `Content-Length` and `Content-Disposition: attachment`.
  - `/log`, `/downloadlog`, `/clearlog` — View, download, or clear `/system.log`.
  - `/config` — View raw `/config.ini`.

## Configuration (`/config.ini`)

| Key | Default | Description |
| --- | --- | --- |
| `sensor_type` | `BME280` | `BME280` or `BMP280` |
| `interval_sec` | `60` | Logging interval in seconds |
| `rtc_sync_every` | `60` | Re-sync system clock from DS3231 RTC every N readings (`0` = boot only) |
| `utc_offset_hours` | `2.0` | Local timezone offset from UTC (e.g. `2.0` for SAST/GMT+2) |
| `sea_level_hpa` | `1013.25` | Reference sea-level pressure for altitude calculation |
| `i2c_scan` | `1` | `1` = scan I2C bus on boot, `0` = skip |
| `log_level` | `INFO` | `ERROR`, `INFO`, `DEBUG`, or `TRACE` |
| `wifi_mode` | `AP` | `AP` (Server) or `STA` (Client) |
| `sta_ssid` | *(empty)* | Router SSID when `wifi_mode=STA` |
| `sta_pass` | *(empty)* | Router password when `wifi_mode=STA` |