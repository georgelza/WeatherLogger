# D1 Mini BME280 / BMP280 Environmental Data Logger

A compact, battery-powered environmental data logger built around a **Wemos D1 Mini (ESP8266)**, **DS3231 I2C RTC**, and a **BME280** (or **BMP280**) sensor. Logs timestamped readings to local LittleFS CSV files and provides an on-demand 2-tab Wi-Fi Web UI for live monitoring, downloading/sharing data, viewing logs, syncing the RTC, and configuring settings.

- **Current Firmware:** `v0.17` (`D1Mini_BME280_Logger.cpp`)
- **Timezone Default:** `UTC+2.0` (`SAST` / `Africa/Johannesburg`)
- **Hostname (STA mode):** `d1-bme280-logger`
- **Fallback AP:** `D1-BME280-Logger` / `logger4231` (`http://192.168.4.1`)

---

## System Architecture

```mermaid
flowchart LR
    BAT["4x AA Battery Pack<br/>(2x2 Series, ~6V)"] --> SW1["SW1 (MTS-102)<br/>Main Power ON/OFF"]
    SW1 --> D1["Wemos D1 Mini (5V / GND)<br/>ESP8266 + LittleFS"]

    SW2["SW2 (MTS-102)<br/>Mode Select"] -->|D6 INPUT_PULLUP| D1
    D1 -->|D5 + 1 kΩ| LED["Status LED<br/>(Solid = Log, Blink = Wi-Fi)"]

    subgraph I2C ["Shared I2C Bus (3.3V, GND, D1/SCL, D2/SDA)"]
        RTC["DS3231 RTC (0x68)<br/>+ CR2032 Backup Cell"]
        SENS["BME280 (0x60) / BMP280 (0x58)<br/>Addr: 0x76 or 0x77"]
    end

    D1 <--> I2C
    D1 -.->|Wi-Fi AP / STA| UI["2-Tab Web UI<br/>/?tab=live | /?tab=config"]
```

---

## Hardware & Pinout Wiring Table

| Component | Pin / Terminal | Connects To | Notes |
| --- | --- | --- | --- |
| **4× AA Battery Pack** | `+` (Positive) | **SW1** Center/Common | 2×2 series pack (~105 mm long). Both `+` and `−` exit the top; bottom lid holds a row-to-row bridge strip. |
| **4× AA Battery Pack** | `−` (Negative) | **`GND` Rail** | Shared ground across all modules. |
| **SW1 (MTS-102)** | Outer Pin | D1 Mini **`5V`** | Off-board latching toggle: Main Power ON/OFF. |
| **SW2 (MTS-102)** | Center Pin | **`GND` Rail** | Off-board latching toggle: Mode Select (`INPUT_PULLUP`). |
| **SW2 (MTS-102)** | Outer Pin | D1 Mini **`D6`** | Open/`HIGH` = Mode 0 (Logger Only, Wi-Fi OFF). `LOW`/GND = Mode 1 (Logger + Wi-Fi + Web UI). |
| **Status LED** | Anode (`+`, long leg) | **`1 kΩ` Resistor** → D1 Mini **`D5`** | Off-board indicator. OFF = Power Off, Solid ON = Mode 0, Flashing (500 ms) = Mode 1. |
| **Status LED** | Cathode (`−`, flat edge) | **`GND` Rail** | Return to shared ground. |
| **DS3231 RTC** | `VCC` | **`3V3` Rail** | Powered from D1 Mini regulated 3.3V output. |
| **DS3231 RTC** | `GND` | **`GND` Rail** | Shared ground. |
| **DS3231 RTC** | `SCL` | **`SCL` Rail** (D1 Mini **`D1`**) | Shared I2C clock line. |
| **DS3231 RTC** | `SDA` | **`SDA` Rail** (D1 Mini **`D2`**) | Shared I2C data line. |
| **BME280 / BMP280** | `VCC` / `VIN` | **`3V3` Rail** | Powered from D1 Mini 3.3V output. |
| **BME280 / BMP280** | `GND` | **`GND` Rail** | Shared ground. |
| **BME280 / BMP280** | `SCL` | **`SCL` Rail** (D1 Mini **`D1`**) | Shared I2C clock line. |
| **BME280 / BMP280** | `SDA` | **`SDA` Rail** (D1 Mini **`D2`**) | Shared I2C data line. |

---

## Veroboard Layout Guide

Mount **all components on the non-copper (plain) side** and solder on the copper strip side. With the copper strips running **vertically (top-to-bottom)**:

```text
  [ Non-copper / Component Side facing you ]
  Col 1-4 (Continuous Rails)   |   Main Component Zone (Cut strips between D1 Mini rows)
  ──────────────────────────────────────────────────────────────────────────────────────
  3V3  GND  SCL  SDA           |   [ Wemos D1 Mini ]      (top end, USB facing out)
   │    │    │    │            |        │     │
   ├────┼────┼────┼────────────┤   (cut copper tracks between opposite D1 Mini pin rows)
   │    │    │    │            |
   │    │    │    │            |   [ DS3231 RTC ]         (middle, CR2032 accessible)
   │    │    │    │            |
   │    │    │    │            |   [ BME280 / BMP280 ]    (bottom end, near case vents)
   │    │    │    │            |
   │    │    │    │            |   [ 1 kΩ Resistor ]      (D5 -> flying lead to LED +)
```

### Assembly Checklist
1. Assign the first 4 continuous vertical strips along one edge as shared bus rails: **`3V3`**, **`GND`**, **`SCL` (`D1`)**, and **`SDA` (`D2`)**—do not cut these 4 strips.
2. Cut the copper strips cleanly between the two parallel pin rows of the **Wemos D1 Mini** (spin a 3 mm drill bit by hand) so opposite pins do not short together.
3. Keep the **BME280/BMP280** at the end opposite the ESP8266 RF shield to minimize self-heating from the Wi-Fi chip.
4. Run flying leads off-board to **SW1** (Power), **SW2** (Mode), and the **Status LED**.
5. Before inserting the D1 Mini or applying battery power, verify with a multimeter in continuity mode that **`3V3` and `GND` are not shorted** and adjacent D1 Mini strips are isolated.

---

## 2×2 Series AA Battery Pack Design

```text
        TOP (feeds exit near D1 Mini & SW1)
       ┌─────────┐   ┌─────────┐
       │   (+)   │   │   (−)   │   <── + to SW1, − to GND rail
       │  AA #1  │   │  AA #4  │
       │   (−)   │   │   (+)   │
       ├─────────┤   ├─────────┤
       │   (+)   │   │   (−)   │
       │  AA #2  │   │  AA #3  │
       │   (−)   │   │   (+)   │
       └────┬────┴───┴────┬────┘
            └─────────────┘
        BOTTOM LID (conductive row-to-row bridge strip)
```

- **Voltage:** 4× Alkaline AA in series (`~6.0V` fresh, dropping to `~4.8V` depleted) or 4× NiMH (`~4.8V` nominal).
- **Wiring advantage:** Both `+` and `−` exit the top directly adjacent to the D1 Mini and SW1—no long wire runs back up from the bottom.

---

## Operating Modes & Status LED

| SW2 (`D6`) State | Mode | Wi-Fi | Web UI | Status LED (`D5`) |
| --- | --- | --- | --- | --- |
| Power OFF (SW1 Open) | Powered Off | OFF | Unavailable | **OFF** |
| Open / `HIGH` | **Mode 0** (Logger Only) | OFF (`forceSleepBegin`) | Unavailable | **Solid ON** |
| Closed to `GND` / `LOW` | **Mode 1** (Logger + Wi-Fi) | ON (STA or AP) | Active on Port 80 | **Flashing (500 ms)** |

---

## Web UI & HTTP Endpoints

### 2-Tab Interface
- **Measurements Tab (`/?tab=live`):** Auto-refreshes every 10 seconds. Shows live sensor cards, configured vs. detected chip ID, RTC status, active CSV filename, LittleFS storage usage, local clock with RTC auto-sync counter, **Sync Time (Sets RTC)**, `system.log` controls, and the **Stored CSV Files** table (**Share** / **Download** / **Del**).
- **Config Tab (`/?tab=config`):** Auto-refresh is paused so form inputs are never overwritten while editing. Includes a link to view raw `/config.ini`.

### Route Reference

| Endpoint | Method | Description |
| --- | --- | --- |
| `/` or `/?tab=live` | `GET` | Live dashboard, RTC status, and stored CSV file list. |
| `/?tab=config` | `GET` | Configuration form. |
| `/download?file=/data_...csv` | `GET` | Forces browser download with explicit `Content-Length` and `Content-Disposition: attachment`. |
| `/delete?file=/data_...csv` | `GET` | Deletes a non-active CSV file and redirects to `/`. |
| `/log` | `GET` | Displays `/system.log` in the browser. |
| `/downloadlog` | `GET` | Forces browser download of `/system.log` with explicit `Content-Length`. |
| `/clearlog` | `GET` | Clears `/system.log` and redirects to `/`. |
| `/config` | `GET` | Displays raw `/config.ini`. |
| `/saveconfig` | `POST` | Saves `/config.ini`, redirects to `/?tab=live` with status bar confirmation (restarts automatically if `sensor_type` or Wi-Fi settings changed). |
| `/settime?epoch=<unix>` | `GET` | Sets ESP8266 system clock and DS3231 RTC (UTC). **Does not rename or change the active CSV file.** |

---

## Configuration (`/config.ini`)

| Key | Default | Valid Values / Notes |
| --- | --- | --- |
| `sensor_type` | `BME280` | `BME280` (`0x60`, adds humidity & dew point) or `BMP280` (`0x58`). |
| `interval_sec` | `60` | Logging interval in seconds (`>= 1`). |
| `rtc_sync_every` | `60` | Re-sync ESP8266 system clock from DS3231 every N readings (`0` = boot-only). |
| `utc_offset_hours` | `2.0` | Offset from UTC in hours (`-12.0` to `14.0`, supports `.5` steps; `2.0` = SAST/GMT+2). |
| `sea_level_hpa` | `1013.25` | Reference sea-level pressure for altitude calculation (`800`–`1100`). |
| `i2c_scan` | `1` | `1` = run I2C bus scanner & chip ID check on boot, `0` = skip. |
| `log_level` | `INFO` | `ERROR`, `INFO`, `DEBUG`, or `TRACE`. |
| `wifi_mode` | `AP` | `AP` (Server: `D1-BME280-Logger`) or `STA` (Client). |
| `sta_ssid` | *(empty)* | Router SSID when `wifi_mode=STA`. |
| `sta_pass` | *(empty)* | Router password when `wifi_mode=STA`. |

---

## CSV File Naming & Columns

- **One file per boot:** Created once in `setup()`; time syncs (boot, periodic, or manual) never rename or split the active file.
- **Filename format:**
  - RTC valid (`year >= 2025`): `/data_YYYYMMDD_HHMMSS.csv` (24 characters — safely under the ESP8266 LittleFS 31-character filename limit).
  - RTC unset fallback: `/data_001.csv` through `/data_999.csv`.
- **Headers:**
  - `BME280`: `timestamp,temp_c,pressure_hpa,humidity_pct,altitude_m,dew_point_c`
  - `BMP280`: `timestamp,temp_c,pressure_hpa,altitude_m`

---

## Troubleshooting

| Symptom | Likely Cause | Fix |
| --- | --- | --- |
| Timestamps show `uptime_Xs` | DS3231 not found or RTC year `< 2025` | Check `D1`/`D2`/`3V3`/`GND` wiring, seat a fresh **CR2032** cell, and click **Sync Time (Sets RTC)** once. |
| `OSF/lostPower flag was set` in `/system.log` | Coin cell lost contact or is weak | Replace the CR2032 cell and click **Sync Time (Sets RTC)** to clear the DS3231 OSF flag. |
| Active file missing from Stored CSV table | Filename exceeded 31 chars on older firmware | Flash `v0.15+` (uses `/data_YYYYMMDD_HHMMSS.csv`). |
| Downloaded CSV is 0 bytes | Older `streamFile()` header mismatch | Flash `v0.13+` (sets explicit `Content-Length` before streaming). |
| No humidity / dew point readings | Sensor is a `BMP280` (`0x58`), not `BME280` (`0x60`) | Check **Detected** on the Measurements tab and set `sensor_type` to match in **Config**. |