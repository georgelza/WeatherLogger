# D1 Mini BME280 / BMP280 Environmental Data Logger

A compact, battery-powered environmental data logger built around a **Wemos D1 Mini (ESP8266)**, **DS3231 I2C RTC**, and a **BME280** (or **BMP280**) sensor. Logs timestamped readings to local LittleFS CSV files and provides an on-demand 2-tab Wi-Fi Web UI for live monitoring, downloading/sharing data, viewing logs, syncing the RTC, and configuring settings.

- **Current Firmware:** `v0.17.3.2` (`D1Mini_BME280_Logger.cpp`)
- **Timezone Default:** `UTC+2.0` (`SAST` / `Africa/Johannesburg`)
- **Hostname (STA mode):** `d1-bme280-logger`
- **Fallback AP:** `D1-BME280-Logger` / `logger4231` (`http://192.168.4.1`)

---

## Wiring Diagram

![Wiring reference showing Table 1 development/USB power and Table 2 battery power with SW1](diagrams/wiring.svg)

The SVG above covers both power options:

- **Option A — Development / Workbench Powered:** micro-USB only, no battery pack, SW1 omitted/bypassed. Use for flashing and testing.
- **Option B — Final Battery Powered:** 4× AA pack with **SW1** main power switch. Battery `+` → SW1 pin 2 (center), SW1 pin 3 (switched) → D1 Mini `5V`, Battery `−` → common `GND` rail.

> **Safety:** Never connect the micro-USB cable while the 4× AA battery pack is installed and SW1 is ON. Always keep **SW1 OFF** (or remove the batteries) before plugging in USB.

---

## System Architecture

```mermaid
flowchart LR
    USB["Micro-USB 5V<br/>(Development / Use)"] -.->|"No batteries installed"| D1
    BAT["4x AA Battery Pack<br/>(2x2 Series, ~6V)"] --> SW1["SW1 (MTS-102)<br/>Main Power ON/OFF"]
    SW1 -->|"Switched 5V"| D1["Wemos D1 Mini (5V / GND)<br/>ESP8266 + LittleFS"]

    SW2["SW2 (MTS-102)<br/>Mode Select"] -->|D6 INPUT_PULLUP| D1
    D1 -->|D5 + 1 kΩ| LED["Status LED<br/>(Solid = Mode 0, Blink = Mode 1)"]

    subgraph I2C ["Shared I2C Bus (3V3, GND, D1/SCL, D2/SDA)"]
        RTC["DS3231 RTC (0x68)<br/>+ CR2032 Backup Cell"]
        SENS["BME280 (0x60) / BMP280 (0x58)<br/>Addr: 0x76 or 0x77"]
    end

    D1 <--> I2C
    D1 -.->|Wi-Fi AP / STA| UI["2-Tab Web UI<br/>/?tab=live | /?tab=config"]
```

---

## Pin Labels on the D1 Mini

Your D1 Mini silkscreen is split across two rows (as viewed with the USB port at the bottom):

- **Top Row (left to right):** `3V3`, `D8`, `D7`, `D6`, `D5`, `D0`, `A0`, `RST`
- **Bottom Row (left to right):** `5V`, `G` (GND), `D4`, `D3`, `D2`, `D1`, `RX`, `TX`

In the tables below, `G` is the same pin as `GND`.

---

## Pin-to-Pin Wiring Tables

### Table 1: Development Wiring (USB Powered — No Batteries)

Use this configuration for breadboard testing and flashing over micro-USB with no battery pack attached.

| D1 Mini Pin | Connects To |
| --- | --- |
| **`3V3`** | Shared `3V3` rail → **DS3231 `VCC`/`Vin`** & **BME280/BMP280 `VCC`** |
| **`GND` (`G`)** | Shared `GND` rail → **DS3231 `GND`**, **BME280/BMP280 `GND`**, **SW2 Center Pin**, **Status LED Cathode (`−`)** |
| **`D1` (SCL)** | Shared `SCL` rail → **DS3231 `SCL`** & **BME280/BMP280 `SCL`** |
| **`D2` (SDA)** | Shared `SDA` rail → **DS3231 `SDA`** & **BME280/BMP280 `SDA`** |
| **`D5`** | **`1 kΩ` resistor** → **Status LED Anode (`+`, long leg)** |
| **`D6`** | **SW2 Outer Pin 3** (`INPUT_PULLUP`: Open = Mode 0 Logger Only, GND = Mode 1 Wi-Fi) |
| **`5V`** | *(Unconnected — powered via micro-USB)* |
| **`D0`, `D3`, `D4`, `D7`, `D8`, `A0`, `RST`, `RX`, `TX`** | *(Unused)* |

**Also in Table 1:** SW1 pins 1, 2, 3 are unconnected/bypassed; Battery Pack is not present. SW2 Pin 2 (center) → `GND` rail; SW2 Pin 1 → unconnected (Mode 0 resting position). RTC `BAT`, `SQW`, `32K`, `RST` and BME280 `CSB`, `SDO` are unconnected.

### Table 2: Final Build Wiring (Battery Powered + SW1 Power Switch)

Same as Table 1, with the **4× AA battery pack** and **SW1 (Main Power ON/OFF)** added.

| D1 Mini Pin | Connects To |
| --- | --- |
| **`3V3`** | Shared `3V3` rail → **DS3231 `VCC`/`Vin`** & **BME280/BMP280 `VCC`** |
| **`GND` (`G`)** | Shared `GND` rail → **Battery Pack `−`**, **DS3231 `GND`**, **BME280/BMP280 `GND`**, **SW2 Center Pin**, **Status LED Cathode (`−`)** |
| **`D1` (SCL)** | Shared `SCL` rail → **DS3231 `SCL`** & **BME280/BMP280 `SCL`** |
| **`D2` (SDA)** | Shared `SDA` rail → **DS3231 `SDA`** & **BME280/BMP280 `SDA`** |
| **`D5`** | **`1 kΩ` resistor** → **Status LED Anode (`+`, long leg)** |
| **`D6`** | **SW2 Outer Pin 3** (`INPUT_PULLUP`: Open = Mode 0 Logger Only, GND = Mode 1 Wi-Fi) |
| **`5V`** | **SW1 Pin 3** *(outer, switched)* ← **SW1 Pin 2** *(center/common)* ← **Battery Pack `+`** *(~6.0V fresh 4× AA series)* |
| **`D0`, `D3`, `D4`, `D7`, `D8`, `A0`, `RST`, `RX`, `TX`** | *(Unused)* |

**Switch & power lead summary (Table 2):**

| Lead / Switch Terminal | Connects To |
| --- | --- |
| **4× AA Pack `+`** | SW1 Pin 2 (center/common) |
| **4× AA Pack `−`** | Shared `GND` rail |
| **SW1 Pin 1** *(outer)* | Unconnected (Power OFF resting position) |
| **SW1 Pin 2** *(center)* | 4× AA Pack `+` |
| **SW1 Pin 3** *(outer)* | D1 Mini `5V` (Power ON when switched) |
| **SW2 Pin 1** *(outer)* | Unconnected (Mode 0 resting position) |
| **SW2 Pin 2** *(center)* | Shared `GND` rail |
| **SW2 Pin 3** *(outer)* | D1 Mini `D6` (`LOW` = Mode 1 / Wi-Fi ON) |
| **Status LED Anode (`+`)** | D1 Mini `D5` via `1 kΩ` resistor |
| **Status LED Cathode (`−`)** | Shared `GND` rail |

> **USB Flashing With Final Wiring:** You can still flash and power the D1 Mini via its micro-USB port with no batteries installed. If batteries **are** installed, turn **SW1 OFF** first so 6V battery power and 5V USB power never fight on the `5V` rail.

---

## Prepared Veroboard (As-Built from `board/1.png` & `board/2.png`)

![Prepared Veroboard wiring reference](diagrams/board-wiring.svg)

The prepared board uses an 18-column × 24-row stripboard (columns 53→36, rows A–X; copper strips run horizontally along rows):

- **RTC / BME shared bus:** DS3231 pins at col 49 and BME280/BMP280 pins at col 45 share copper rows **D = SDA, E = SCL, F = GND (black), G = 3V3/VCC (red)**. Only the four required pins remain fitted on each module.
- **D1 sockets:** rows **O–V**, left leg at col 52, right leg at col 43.
  - Left leg (top→bottom): `RST, A0, D0, D5, D6, D7, D8, 3V3`
  - Right leg (top→bottom): `TX, RX, D1 (SCL), D2 (SDA), D3, D4, GND, 5V`
- **Pending cut:** split the 8 horizontal strips for rows **O–V** between columns **49 and 48**. This leaves col 50/51 wires with the left leg and col 48/46/45/44 wires with the right leg.
- **Bus links:** row G (3V3) → col50 V (red); row F (GND) → col48 U (black); row E (SCL) → col44 Q (grey); row D (SDA) → col44 R (grey).
- **LED / mode:** `1 kΩ` resistor between col50 rows I↔L; **red** from D5 (left leg row R) → col51 row L → R1 input; **white** from R1 output (row I col51) → off-board `#1 LED+`; **white** from D6 (left leg row S) → off-board `#3 SW2`.
- **Power / switch:** red from D1 `5V` (right leg row V) → off-board **SW1** → red return to **row W col44** (first row below the D1 legs) → red off-board to `#4 Battery +`.
- **Off-board grounds (black):** row F / row U GND strip between the D1 legs feeds `#1 LED−` (row U col47), `#3 SW2−` (row U col46), and `#4 Battery−` (row U col45).
- **Off-board leads:** `#1 LED` (white + black), `#2 SW1` (red + red), `#3 SW2` (white + black), `#4 Battery feed` (red + black).
- **Colour convention on the diagram:** red = 3V3 / 5V, black = GND, white = LED+ / D6, grey = I2C SCL/SDA.

---

## Veroboard Layout Guide (Initial Design Reference)

Mount **all components on the non-copper (plain) side** and solder on the copper strip side. With the copper strips running **vertically (top-to-bottom)**:

```text
  [ Non-copper / Component Side facing you ]
  Left Zone (Sensors)          |   Gap        |   Right Zone (D1 Mini)
  ────────────────────────────────────────────────────────────────────────
  [ BME280 / BMP280 ]          |              |   [ Wemos D1 Mini ]
  (SDO CSB SDA SCL GND VCC)    |  [ 1 kΩ ]    |   Top row: 3V3..RST
                               |  Resistor    |   -- cut vertical strips --
  [ DS3231 RTC ]               |              |   Bottom row: 5V..TX
  -- cut between RTC rows --   |              |
```

### Assembly & Soldering Checklist

**Assembly**
1. **Cut the vertical strips** between the two parallel pin rows of the **Wemos D1 Mini** (use a 3 mm drill bit spun by hand).
2. **Cut the vertical strips** between the two parallel pin rows of the **DS3231 RTC** so `Vin`/`GND` and `SCL`/`SDA` do not short together.
3. **Wire the 4 shared I2C/power bus lines:** `3V3`, `GND`, `SCL` (`D1`), and `SDA` (`D2`) joining the D1 Mini, DS3231, and BME280/BMP280.
4. **Place the `1 kΩ` resistor** in the center gap between `D5` and an isolated unused strip for the Status LED anode flying lead.
5. **Off-board flying leads** (all terminated cleanly on the Veroboard):
   - **Battery `+`:** Isolated landing pad → SW1 Center → SW1 Outer → `5V` strip.
   - **Battery `−`:** `GND` strip.
   - **SW2:** Center → `GND` strip; Outer → `D6` strip.
   - **Status LED:** Anode (`+`) → resistor output strip; Cathode (`−`) → `GND` strip.
6. **Multimeter pre-power check:** Confirm **no continuity beep** between `3V3`↔`GND`, `5V`↔`GND`, `SCL`↔`SDA`, and DS3231 `Vin`↔`GND`.
7. Keep the **BME280/BMP280** at the end opposite the ESP8266 RF shield to minimize self-heating from the Wi-Fi chip.


**Quick Pre-Power Check**

Before connecting the 4× AA pack or plugging in USB, run a quick multimeter continuity test:
 
- Check 3V3 to GND (no continuous beep).
- Check 5V to GND (no continuous beep).
- Check SCL (D1) to SDA (D2) (no continuous beep).
- Check across the DS3231's Vin and GND pins (no continuous beep).

Once all four pass, you're safe to solder the modules down and power it up for a quick test. Let me know how the first boot goes, and we'll update README.md with the finalized layout once it's running.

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
| `storage_warn_percent` | `90.0` | Internal LittleFS usage warning threshold (`1`–`99` %). When reached: `Storage warning` log + LED 250 ms flash. Configurable on Web UI **Config** tab. |
| `wifi_mode` | `AP` | `AP` (Server: `D1-BME280-Logger`) or `STA` (Client). |
| `sta_ssid` | *(empty)* | Router SSID when `wifi_mode=STA`. |
| `sta_pass` | *(empty)* | Router password when `wifi_mode=STA`. |

---

## CSV File Naming & Columns

- **One timestamped file per boot:** Created only after a valid RTC/system time is available; time syncs after that never rename or split the active file.
- **Filename format:** `/data_YYYYMMDD_HHMMSS.csv` (24 characters — safely under the ESP8266 LittleFS 31-character filename limit).
- **No valid RTC time at boot:** CSV creation is **deferred** (no `/data_001.csv` or `uptime_` rows are written). Fix/sync the RTC time via **Sync Time (Sets RTC)**; the first valid sync creates the timestamped CSV.
- **Headers (v0.17.3+):**
  - `BME280`: `timestamp,temp_c,pressure_hpa,humidity_pct,dew_point_c`
  - `BMP280`: `timestamp,temp_c,pressure_hpa`
- **Altitude is no longer a per-row CSV column.** Legacy files from `v0.17.2` and earlier may still contain `altitude_m`.

---

## Known Behaviour: `altitude_m` Is Pressure-Derived

The BME280/BMP280 measures **absolute barometric pressure**, not altitude. Any altitude value is derived from pressure using the configured `sea_level_hpa` (default `1013.25 hPa`). Normal weather/local pressure changes therefore make pressure-derived altitude drift even when the logger has not moved.

**v0.17.3 behaviour:** altitude is computed **once at startup** from the initial pressure reading and logged to `/system.log` (and shown as `Altitude (startup)` on the Web UI). It is **not written on every CSV row**, because the location/altitude is assumed fixed. CSV rows carry pressure only; any change seen in the CSV is a pressure change.

```text
[...] [INFO] Startup altitude (pressure-derived, fixed location): 44.12 m (sea_level_hpa=1013.25 hPa)
```

Example from `logs/data_20261229_193050.csv`:

| Time | Pressure | Calculated altitude |
| --- | ---: | ---: |
| 19:31:05 | 1007.96 hPa | 44.12 m |
| 21:26:21 | 1009.52 hPa | 31.10 m |

A +1.56 hPa pressure change produced roughly −13 m of apparent altitude change (about 8.3 m per hPa near sea level). Treat `altitude_m` as **pressure altitude**, not true elevation; `pressure_hpa` is the reliable direct measurement.

---

## TODO / Feature Enhancement — GPS-Assisted Altitude & Pressure Reference

Goal: use a GPS fix to anchor location/altitude, derive the local sea-level reference pressure, and then log pressure as a meaningful pressure change rather than a drifting pressure-derived altitude.

- [ ] **GPS module support** — add an optional UART GPS module (e.g. NEO-6M / NEO-M8N / ATGM336H), configurable in `/config.ini` (enable, RX/TX pins or SoftwareSerial/HardwareSerial, baud).
- [ ] **Parse NMEA fix data** — read and validate fix: latitude, longitude, GPS altitude, satellite count, HDOP, fix quality, UTC time.
- [ ] **Use GPS altitude as fixed site altitude** — when a valid 3D fix is available, treat the GPS altitude (averaged over a stationary period) as the local site elevation instead of deriving elevation from pressure.
- [ ] **Derive local reference pressure** — from GPS altitude `h` and measured pressure `P`, compute the local sea-level-equivalent pressure:
  `P0 = P / (1 - h / 44330)^5.255`
  Store/use this `P0` as the local `sea_level_hpa` calibration, with smoothing/validation and a config override (`gps_altitude_m` / `sea_level_hpa`).
- [ ] **Keep GPS & pressure roles separate** — do not replace each sample's pressure with noisy GPS altitude; use GPS altitude/pressure pair to establish the fixed reference, then log pressure changes relative to the site baseline.
- [ ] **Log GPS fields** (when enabled): `gps_fix`, `lat`, `lon`, `alt_gps_m`, `satellites`, `hdop` — and expose altitude source (`pressure-derived` vs `gps-anchored`).
- [ ] **Pressure-focused CSV option** — log raw `pressure_hpa` + baseline/trend/anomaly (e.g. `pressure_delta_hpa` or `qnh_hpa`) so a stationary logger records pure atmospheric pressure change; keep existing CSV columns backward-compatible.
- [ ] **Fallback behaviour** — if no valid GPS fix (indoors, startup, weak signal), retain the configured `sea_level_hpa` and clearly flag `altitude_m` as pressure-derived/uncalibrated.
- [ ] **Stationary baseline / drift check** — optionally detect when the unit is stationary (GPS movement + pressure stability) and report pressure change relative to the session/start baseline.
- [ ] **Doc/UI updates** — add GPS status, fix quality, GPS altitude and derived local `P0` to Web UI / `/system.log`; document wiring, power budget and GPS vertical-accuracy limits.

**Caveat:** consumer GPS vertical accuracy is typically ±5–15 m (and worse indoors), while 1 hPa ≈ 8.3 m near sea level. For best results average a stationary GPS fix or enter a known site elevation; GPS is best used as a **site pressure reference anchor**, not as a live high-resolution altitude sensor.

---

## Startup Supply-Voltage Logging (v0.17.1)

At every boot the firmware logs the supply/battery voltage to `/system.log`:

```text
[...] [INFO] Startup supply voltage (5V pin / A0 divider): 5.98 V
```

**Hardware requirement:** the D1 Mini cannot measure its 5V pin internally. Add an external **1:1 resistor divider** from the `5V` rail to `A0` and `GND`:

```text
5V rail ──[100 kΩ]── A0 ──[100 kΩ]── GND
```

- With SW1 ON and batteries only (USB disconnected), this reports the 4× AA pack voltage under load.
- With USB connected it reports the USB 5V rail.
- D1 Mini A0 full scale is ~3.2 V; the 1:1 divider doubles the reading (6.4 V max).

**RTC coin cell voltage:** the DS3231 has no readable battery-voltage register or ADC, so firmware **cannot probe the CR2032 voltage**. Measure the cell directly across the CR2032 holder with a multimeter (power off); ~3.0 V is good, replace below ~2.7 V.

Added in **v0.17.2**: at boot the RTC discovery line in `/system.log` logs the readable health indicators instead:

```text
[...] [INFO] RTC confirmed: DS3231 at 0x68 | OSF/lostPower flag=clear | RTC time=valid | coin-cell voltage: not measurable by DS3231 (measure CR2032 directly)
```

- `OSF/lostPower flag=SET` means the DS3231 lost time/backup power — check or replace the CR2032 (and click **Sync Time (Sets RTC)**).
- `RTC time=INVALID (<2025)` means the clock date is unset/invalid.

---

## Boot Logging & Firmware Log Rotation (v0.17.3.2)

- The DS3231 RTC is initialized and synced **before** the boot log lines are written, so boot entries use real `YYYY-MM-DD HH:MM:SS` timestamps instead of `uptime_0s` whenever the RTC time is valid.
- The firmware stores its version in `/fw.version`. When a **new firmware version** boots, the old `/system.log` is renamed to `/system_prev.log` (single previous-log archive) and a new `/system.log` starts clean with the current version:
  ```text
  [...] [INFO] === Booting D1 Mini BME280 Logger v0.17.3.2 ===
  [...] [INFO] Firmware updated: v0.17.3 -> v0.17.3.2 (previous system.log kept as /system_prev.log)
  ```
- Same-version reboots keep appending to `/system.log`.

---

## Storage-Space Exception Warning (v0.17.3.1)

The firmware checks internal LittleFS usage at boot and once per second while running:

- **Warning threshold: configurable via `storage_warn_percent` / Web UI Config tab (default 90% used, range 1–99%).**
- If usage reaches **≥90%**, the firmware:
  - logs an `[ERROR] Storage warning: LittleFS xx.x% used ...` line to `/system.log` (once when the threshold is crossed)
  - overrides the normal mode LED and flashes the status LED at **250 ms** intervals
  - logs a recovery `[INFO] Storage OK ... — warning cleared.` line when usage drops below 90%
- Remedy: download and delete old CSV files via the Web UI to free internal flash space.
- LED behaviour summary:
  - Solid ON = Mode 0 (logger only)
  - 500 ms flash = Mode 1 (logger + Wi-Fi)
  - **250 ms flash = storage-space exception (≥90% used)**

---

## Troubleshooting

| Symptom | Likely Cause | Fix |
| --- | --- | --- |
| LED flashing every 250 ms / no new CSV rows | Internal LittleFS is ≥90% full | Download and delete old CSV files via Web UI; check `/system.log` for `Storage warning` entry. |
| Active File shows `(waiting for valid RTC time)` / no CSV created | DS3231 not found or RTC year `< 2025` at boot | Check `D1`/`D2`/`3V3`/`GND` wiring, seat a fresh **CR2032** cell, and click **Sync Time (Sets RTC)** once; the timestamped CSV is then created. |
| `OSF/lostPower flag was set` in `/system.log` | Coin cell lost contact or is weak | Replace the CR2032 cell and click **Sync Time (Sets RTC)** to clear the DS3231 OSF flag. |
| Active file missing from Stored CSV table | Filename exceeded 31 chars on older firmware | Flash `v0.15+` (uses `/data_YYYYMMDD_HHMMSS.csv`). |
| Downloaded CSV is 0 bytes | Older `streamFile()` header mismatch | Flash `v0.13+` (sets explicit `Content-Length` before streaming). |
| No humidity / dew point readings | Sensor is a `BMP280` (`0x58`), not `BME280` (`0x60`) | Check **Detected** on the Measurements tab and set `sensor_type` to match in **Config**. |
| No serial port / D1 Mini not detected on Mac | Missing USB-to-serial driver or charge-only cable | Install CH340 (or CP2102) macOS driver, use a **data-capable** micro-USB cable, and check `ls /dev/cu.usb* /dev/cu.wchusbserial*`. |
| Upload fails or times out | High upload speed / wrong port | Lower **Upload Speed** to `115200`, select the matching `/dev/cu.*` port, and keep **SW1 OFF** with no batteries installed. |
| Compile error: missing library header | Required libraries not installed | Install **Adafruit Unified Sensor**, **Adafruit BME280 Library**, **Adafruit BMP280 Library**, and **RTClib** in Library Manager. |

---

---

## Preparing Your Mac & Arduino IDE Setup

Follow these steps to prepare macOS and Arduino IDE to compile and flash `D1Mini_BME280_Logger.cpp`.

### 1. Install Arduino IDE (macOS)

Install **Arduino IDE 2.x** using Homebrew:

```bash
brew install --cask arduino-ide
```

Alternatively, download the Apple Silicon build from [arduino.cc](https://www.arduino.cc/en/software).

### 2. Install USB-to-Serial Drivers (macOS)

Most Wemos D1 Mini clones use the **CH340** USB-to-serial chip (some use CP2102).

- **CH340:** Download and install the macOS driver from WCH (`CH34xVCPDriver.dmg`), or install via Homebrew if needed.
- **CP2102 (if applicable):** Install the Silicon Labs CP210x VCP driver.
- **Verify:** Plug in the D1 Mini via a **data-capable** micro-USB cable and run in Terminal:

  ```bash
  ls /dev/cu.usb* /dev/cu.wchusbserial*
  ```

  You should see a device such as `/dev/cu.wchusbserial1410` or `/dev/cu.usbserial-...`.

### 3. Configure Arduino IDE for ESP8266

1. Open **Arduino IDE → Settings (`Cmd + ,`)**.
2. In **Additional Boards Manager URLs**, add:

   ```text
   https://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```

3. Open **Tools → Board → Boards Manager...**, search for **`esp8266`**, and install **esp8266 by ESP8266 Community**.

### 4. Board Settings in Arduino IDE

Select the following under **Tools**:

| Setting | Value |
| --- | --- |
| **Board** | `LOLIN(WEMOS) D1 R2 & mini` |
| **Upload Speed** | `921600` (drop to `115200` if flashing fails) |
| **CPU Frequency** | `80 MHz` |
| **Flash Size** | `4MB (FS:2MB OTA:~1019KB)` (gives 2 MB for LittleFS CSV storage) |
| **Port** | `/dev/cu.wchusbserial...` (your D1 Mini port) |

### 5. Required Libraries

Open **Sketch → Include Library → Manage Libraries...** and install:

| Library | Author | Purpose |
| --- | --- | --- |
| **Adafruit Unified Sensor** | Adafruit | Dependency for BME280/BMP280 libraries |
| **Adafruit BME280 Library** | Adafruit | Temperature, pressure, humidity (`0x60`) |
| **Adafruit BMP280 Library** | Adafruit | Temperature, pressure (`0x58`) |
| **RTClib** | Adafruit | DS3231 I2C Real-Time Clock (`0x68`) |

*(Built-in ESP8266 core libraries used: `Wire.h`, `ESP8266WiFi.h`, `ESP8266WebServer.h`, `LittleFS.h`, `time.h`.)*

### 6. Flashing Notes

- Rename or place `D1Mini_BME280_Logger.cpp` inside a matching sketch folder (e.g., `D1Mini_BME280_Logger/D1Mini_BME280_Logger.ino`) when opening in Arduino IDE.
- **Safety:** Always keep **SW1 OFF** (or remove the AA batteries) before plugging in the micro-USB cable. Never connect USB and the 4× AA battery pack at the same time.
- For serial diagnostics, open **Tools → Serial Monitor** at **115200 baud**.

---
