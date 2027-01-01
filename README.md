# esphome-sensostar

**Custom ESPHome Component for Engelmann SensoStar Heat Meters**

This ESPHome integration enables reading detailed heat consumption data from Engelmann SensoStar U heat meters and makes it available in Home Assistant.

---

## 🔧 Features

- 📊 **Sensor Readings**
  - Energy consumption (kWh)
  - Cooling energy (kWh) for combined heat/cooling meters, see [Combined heat/cooling meters](#6-combined-heatcooling-meters-optional)
  - Flow rate (m³/h)
  - Volume (m³)
  - Power (W)
  - Flow temperature (°C)
  - Return temperature (°C)
  - Temperature difference (ΔT)
  - Maximum values, due-date values, operating days, serial number and meter clock, read once a day, see [Additional values](#7-additional-values-optional)
  - Meter status (text)
  - Battery voltage (via ADC)

- 🧠 **Home Assistant Integration**
  - Native API support, can be [switched off](#8-switching-off-the-home-assistant-api-optional) if only MQTT is used
  - MQTT with Home Assistant discovery
  - OTA updates
  - Built-in web interface

- 🕹 **Controls**
  - Template button for instant battery reading
  - Template button for instant Wi-Fi signal strength reading (WiFi variants)
  - MQTT broker address, port, username, password configurable at runtime
  - MQTT enable/disable switch (persisted across reboots)
  - Home Assistant API enable/disable switch (web interface only, persisted across reboots)
  - Reboot, safe mode and factory reset buttons

- 💡 **LED Indicators**
  - Flash programming
  - Wi-Fi / Ethernet link status
  - Heartbeat (device activity)
  - New data received from the SensoStar meter

---

## 🧩 Repository Structure

The firmware uses a **modular package architecture**. A thin device file selects the hardware variant and connectivity module; all shared logic lives in reusable packages.

```
esphome-sensostar/
├── sensostar_black.yaml        # Device file: ESP32-S3 / WiFi  (black PCB)
├── sensostar_red.yaml          # Device file: ESP32-C6 / WiFi  (red PCB)
├── sensostar_white_WLAN.yaml    # Device file: ESP32-C6 / WiFi  (white PCB)
├── sensostar_white_LAN.yaml     # Device file: ESP32-C6 / Wired LAN via W5500 (white PCB)
├── sensostar_white_LAN_WLAN.yaml # Device file: ESP32-C6 / Wired LAN (W5500) + WiFi fallback (white PCB)
└── packages/
    ├── sensostar_base.yaml     # Shared: sensors, MQTT, scripts, LED outputs
    ├── sensostar_wifi.yaml     # Connectivity: WiFi + AP-mode blink
    ├── sensostar_eth.yaml      # Connectivity: W5500 Ethernet
    └── sensostar_eth_wifi.yaml # Connectivity: W5500 Ethernet + WiFi fallback
```

Each device file defines board-specific substitutions (chip, pin mapping) and then includes two packages:

```yaml
packages:
  base:         !include packages/sensostar_base.yaml
  connectivity: !include packages/sensostar_wifi.yaml   # or sensostar_eth.yaml / sensostar_eth_wifi.yaml
```

> **Custom `on_boot`:** If you add your own `on_boot:` to a device file, write it as a list. With the single-block form, ESPHome drops the boot actions of the packages without an error message:
>
> ```yaml
> esphome:
>   on_boot:
>     - priority: -100
>       then:
>         - logger.log: "My boot action"
> ```

### Hardware Variants

| File | PCB | Chip | Connectivity |
|------|-----|------|-------------|
| `sensostar_black.yaml` | Black | ESP32-S3 | WiFi |
| `sensostar_red.yaml` | Red | ESP32-C6 | WiFi |
| `sensostar_white_WLAN.yaml` | White | ESP32-C6 | WiFi |
| `sensostar_white_LAN.yaml` | White | ESP32-C6 | Wired LAN (W5500) |
| `sensostar_white_LAN_WLAN.yaml` | White | ESP32-C6 | Wired LAN (W5500) + WiFi fallback |

> The white PCB is available in three variants: use `sensostar_white_WLAN.yaml` for the WiFi-only version, `sensostar_white_LAN.yaml` for the wired Ethernet expansion board (W5500 via FFC adapter), and `sensostar_white_LAN_WLAN.yaml` for the Ethernet expansion board with automatic WiFi fallback (requires ESPHome 2026.8.0 or newer).

### Link LED (green) — `sensostar_white_LAN_WLAN.yaml`

| LED pattern | Meaning |
|-------------|---------|
| Steady on | Wired LAN connected (preferred interface) |
| Slow blink (1 s on / 1 s off) | LAN cable or W5500 module disconnected, WiFi fallback active |
| Short flash (0.2 s on / 1 s off) | No connection (neither LAN nor WiFi) |

> **Note:** A blinking LED does not necessarily mean the device is offline. If WiFi is configured, the device stays reachable via WiFi while LAN is down. Watch the blink rhythm: a slow, even blink means WiFi fallback; a short flash means no connection at all. The **SensoStar Active Network** diagnostic sensor shows the active interface (`LAN`, `WLAN` or `getrennt`).

---

## 🧪 Requirements

- ESPHome installed on your system (the release binaries are built with 2026.12.3; `sensostar_white_LAN_WLAN.yaml` needs 2026.8.0 or newer)
- Home Assistant (optional but recommended)
- Sensostar heat meter — the following have been confirmed to be working:
  - SensoStar U (Engelmann)
  - SensoStar E (Engelmann)
  - Volumess VI E (Wasser-Geräte)
  - microCLIMA EVO (Maddalena)
  - microCLIMA U (Maddalena)
  - Brummerhoop F90U3
  - Molline Wingman C3

**Check compatibility:** Only units with *Modul* are working.

[![SensoStar compatible devices](https://github.com/STB3/esphome-sensostar/raw/main/pictures/sensostar_compatibility.png)](pictures/sensostar_compatibility.png)

---

## 🔌 Hardware Wiring

The SensoStar meter uses a 12-pin internal connector for communication and power. Below is the pinout and how to wire it to the ESP:

| Pin | Function | Connection |
|-----|----------|-----------|
| 1 | NC | — |
| 2 | GND | Connect to ESP GND |
| 3 | VCC | Connected to the internal battery of the meter |
| 4 | NC | — |
| 5 | RX | Connect to ESP UART TX |
| 6 | TX | Connect to ESP UART RX |
| 7 | NC | — |
| 8 | NC | — |
| 9 | NC | — |
| 10 | HW Detect (56 kΩ to GND) | Connect a 56 kΩ resistor to GND |
| 11 | NC | — |
| 12 | GND | Connect to ESP GND |

> **Note:** "NC" means *Not Connected*. Be sure to use level shifting or protective circuitry if needed, depending on your ESP model and power requirements.

[![SensoStar internal connector](https://github.com/STB3/esphome-sensostar/raw/main/pictures/Sensostar_internal_connector.png)](pictures/Sensostar_internal_connector.png)

---

## 📷 Example Hardware

### Version 1 — Black PCB (ESP32-S3)

[![SensoStar Hardware V1](https://github.com/STB3/esphome-sensostar/raw/main/pictures/Sensostar_w_ESP32_Sensostar.png)](pictures/Sensostar_w_ESP32_Sensostar.png)

[![SensoStar Hardware V1 detail](https://github.com/STB3/esphome-sensostar/raw/main/pictures/ESP_Sensostar.png)](pictures/ESP_Sensostar.png)

### Version 2 — Red PCB (ESP32-C6 / WiFi)

[![SensoStar Hardware V2](https://github.com/STB3/esphome-sensostar/raw/main/pictures/ESP_Sensostar_V2.png)](pictures/ESP_Sensostar_V2.png)

### Version 3 — White PCB (ESP32-C6 / WiFi or Wired LAN)

[![SensoStar Hardware V3](https://github.com/STB3/esphome-sensostar/raw/main/pictures/ESPHome_Sensostar_white_LAN.jpg)](pictures/ESPHome_Sensostar_white_LAN.jpg)

Sensostar assembled with LAN-version

[![SensoStar Hardware V3](https://github.com/STB3/esphome-sensostar/raw/main/pictures/ESPHome_Sensostar_white_PCB.jpg)](pictures/ESPHome_Sensostar_white_PCB.jpg)

Sensostar with ESPHome Sensostar white

[![SensoStar Hardware V3](https://github.com/STB3/esphome-sensostar/raw/main/pictures/ESPHome_Sensostar_white_LAN_PCB_with_module.jpg)](pictures/ESPHome_Sensostar_white_LAN_PCB_with_module.jpg)

LAN PCB with soldered W5500 LAN module

---

## 🗺 Schematics

### Version 1 — Black PCB

[![Schematic V1](https://github.com/STB3/esphome-sensostar/raw/main/pictures/ESP32_Sensostar.png)](pictures/ESP32_Sensostar.png)

### Version 2 — Red PCB

[![Schematic V2](https://github.com/STB3/esphome-sensostar/raw/main/pictures/ESP32_Sensostar_V2.png)](pictures/ESP32_Sensostar_V2.png)

### Version 3 — White PCB (LAN variant)

[![SensoStar Hardware V3](https://github.com/STB3/esphome-sensostar/raw/main/pictures/ESP32_Sensostar_white.png)](pictures/ESP32_Sensostar_white.png)

---

## 🌐 Interfaces

### Web Interface

[![SensoStar Web Interface](https://github.com/STB3/esphome-sensostar/raw/main/pictures/Sensostar_ESP_WebIF.png)](pictures/Sensostar_ESP_WebIF.png)

### Home Assistant Dashboard

[![SensoStar Home Assistant Integration](https://github.com/STB3/esphome-sensostar/raw/main/pictures/HA_Dash_Sensostar.png)](pictures/HA_Dash_Sensostar.png)

---

## 🚀 Setup Instructions

### 1. Install ESPHome

[ESPHome installation guide](https://esphome.io/guides/installing_esphome.html)

### 2. Clone this repository

```bash
git clone https://github.com/STB3/esphome-sensostar.git
cd esphome-sensostar
```

The `external_components` block is already included in `packages/sensostar_base.yaml` — no manual configuration needed:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/STB3/esphome-sensostar
      ref: main
    components: [ SensoStar_MBus ]
```

### 3. Flash the firmware

Choose the file matching your hardware:

**Black PCB (ESP32-S3 / WiFi)**
```bash
esphome run sensostar_black.yaml
```

**Red PCB (ESP32-C6 / WiFi)**
```bash
esphome run sensostar_red.yaml
```

**White PCB — WiFi**
```bash
esphome run sensostar_white_WLAN.yaml
```

**White PCB — Wired LAN (W5500)**
```bash
esphome run sensostar_white_LAN.yaml
```

**White PCB — Wired LAN (W5500) + WiFi fallback**
```bash
esphome run sensostar_white_LAN_WLAN.yaml
```

#### Firmware git version

The **Firmware Git Version Tag** sensor shows the value of the `git_version` substitution (default: `unknown`). Pass it at build time to embed the current repository version:

```bash
# bash
esphome -s git_version "$(git describe --tags --always --dirty)" run sensostar_white_LAN_WLAN.yaml
```

```powershell
# PowerShell
esphome -s git_version (git describe --tags --always --dirty) run sensostar_white_LAN_WLAN.yaml
```

Use `run` or `compile` here: `upload` only flashes an existing binary and does not rebuild it.

#### Prebuilt firmware (GitHub Releases)

Every [release](https://github.com/STB3/esphome-sensostar/releases) contains two binaries per hardware variant, built by GitHub Actions with `git_version` set to the release tag:

| File | Use |
|------|-----|
| `<variant>-<tag>.factory.bin` | First flash over USB (includes bootloader and partition table), e.g. with [ESPHome Web](https://web.esphome.io) or `esptool --port COM12 write_flash 0x0 <file>` |
| `<variant>-<tag>.ota.bin` | Update over the air via the device web UI or Home Assistant |

`<variant>` is the name of the matching YAML file, e.g. `sensostar_white_LAN_WLAN-v3.1.0.factory.bin`.

> **Wired LAN variant:** Up to and including v2.2.0-beta.5, the web interface of `sensostar_white_LAN` has no upload field for firmware files. To update from one of these versions, use ESPHome over the network:
>
> ```bash
> esphome upload sensostar_white_LAN.yaml --device <ip-address> --file sensostar_white_LAN-<tag>.ota.bin
> ```

**Creating a release (maintainers):** push a tag starting with `v`, or create a new release with a new `v…` tag in the GitHub UI:

```bash
git tag v3.1.0
git push origin v3.1.0
```

The workflow [`.github/workflows/release.yml`](.github/workflows/release.yml) builds all five variants in parallel and attaches the binaries to the release (it creates the release if it does not exist yet). Running it manually from the *Actions* tab only builds and stores the binaries as workflow artifacts. Note: `SensoStar_MBus` is fetched from `main` at build time (`ref: main`), so a release contains the component as it was on `main` when the build ran.

### 4. Connect to WiFi (captive portal)

No `secrets.yaml` is needed: the firmware contains no WiFi credentials. On first boot (or whenever no known network is reachable) the device opens an access point named **Sensostar**. Connect to it and enter your SSID and password via the captive portal. The credentials are stored on the device. The AP-mode LED blinks rapidly until a connection is established.

The wired LAN variant (`sensostar_white_LAN.yaml`) needs no WiFi setup at all. The LAN + WiFi variant works over LAN right away and additionally opens the access point as long as no WiFi network is configured or reachable (optional WiFi fallback).

### 5. Configure MQTT (optional)

MQTT is disabled by default. After the device appears in Home Assistant or the web interface, set the broker parameters under **Configuration**:

1. Enter **MQTT address**, **MQTT port** (default: 1883), **MQTT username**, **MQTT password** (the password can only be set in the web interface, see below)
2. Enable the **MQTT Enabled** switch

All settings are stored in NVS and survive reboots.

> **Note:** During the first minute after boot and after every MQTT (re)connect, the firmware ignores attempts to **clear** the address, port and username (see *Troubleshooting* below). Entering a new, non-empty value always works. To clear a field on purpose, wait one minute and try again.

#### MQTT password

The MQTT password can only be set in the device's web interface. It is not sent to Home Assistant or the MQTT broker, and it is not written to the log. The web interface shows `********` instead of the stored password.

**Updating from v2.2.0-beta.1 or older:** these versions published the password in plain text as a retained MQTT message and logged it when it was changed. The stored password is kept during the update, but the old copies must be removed by hand:

1. After the update, delete the retained topics on the broker (`<device>` is the device name, e.g. `sensostar-v2-a1b2c3`), for example with an MQTT client:
   ```bash
   mosquitto_pub -h <broker> -u <user> -P <password> -r -n -t "<device>/text/4__mqtt_password/state"
   mosquitto_pub -h <broker> -u <user> -P <password> -r -n -t "homeassistant/text/<device>/4__mqtt_password/config"
   ```
2. Change the MQTT password on the broker, then enter the new one in the web interface. The old password may still be in the Home Assistant database, backups and logs.

#### Troubleshooting: MQTT settings lost after a reboot

Some users reported that the MQTT address, port, username or password were empty or wrong after the device restarted. The MQTT address, port and username are exposed as MQTT entities themselves, so anything that publishes to their command topics overwrites the values stored in NVS.

The cause is the broker writing old states back to the device when it reconnects. With the **ioBroker MQTT adapter** (server mode) both of these options must be **unticked**:

- *Server settings* → **Publish states on subscribe** (German UI: *States bei subscribe publizieren*)
- *MQTT settings* → **Publish own states on connect** (German UI: *Eigene States beim Verbinden publizieren*)

Otherwise ioBroker sends its own copy of the device's states, including the MQTT settings, back to the device every time it reconnects.

As an additional safeguard, the firmware ignores **empty** values for MQTT address, port and username during the first 60 seconds after each MQTT (re)connect (and after boot). The device then reports its stored value back, so the broker's copy is corrected as well. Non-empty values are still accepted at any time. To clear a field on purpose, wait one minute after a (re)connect. The window can be changed with the substitution `mqtt_empty_lock_ms` in `packages/sensostar_base.yaml`. This does not protect against a broker sending *wrong non-empty* values, so the ioBroker settings above are still recommended.

> **Note:** Without a Home Assistant API connection, ESPHome restarts the device every 10 hours (`api: reboot_timeout: 600min` in `packages/sensostar_base.yaml`). This is expected and, with the broker configured as above, has no negative effect on MQTT operation. If you do not use the native API, you can switch it off, see [Switching off the Home Assistant API](#8-switching-off-the-home-assistant-api-optional). The restarts then no longer occur.

Credit: solution reported by *nuelle* and confirmed by *Sesamstrasse* in the [Home Assistant community thread](https://community.home-assistant.io/t/engelmann-sensostar-heat-meter-integration-with-esphome/923774/98).

#### Updating from v2.2.0-beta.1 or earlier with MQTT and Home Assistant

The MQTT `unique_id` of each entity now contains the MAC address of the module, so several modules can be used with the same Home Assistant. Before, all modules sent the same IDs, and Home Assistant only accepted the entities of the first one.

Home Assistant treats the new IDs as new entities. If the module was already connected via MQTT, the entities would appear again with the suffix `_2` after the next Home Assistant restart, and the old ones would become unavailable. To keep the entity names:

1. Update the firmware
2. Before restarting Home Assistant, delete the device under **Settings → Devices & services → MQTT**
3. Restart the module (e.g. with **Reboot** in its web interface)

The entities are then created again with their default names. Names, areas and other settings changed by hand must be set again.

This only concerns modules connected to Home Assistant via MQTT. The native ESPHome integration and the MQTT topics (e.g. for ioBroker) are unchanged.

### 6. Combined heat/cooling meters (optional)

Combined heat/cooling meters count heat and cooling separately. Heat energy is shown as **SensoStar Energy**, cooling energy as **SensoStar Cooling Energy**.

The cooling sensor is disabled by default in Home Assistant, because heat-only meters do not send this value. To enable it:

1. Open the device in Home Assistant and select the link showing the number of disabled entities (e.g. *+1 disabled entity*)
2. Select **SensoStar Cooling Energy** and open its **Settings** (top right)
3. Turn on **Enabled** and select **Update**

The entity appears after a short delay. No firmware change is needed.

> **Web interface of the device:** The cooling sensor is hidden there as well. Click the **Show All** button to display it. The button is easy to miss: it is at the very bottom of the entity list, just above the OTA update section. The sensor is hidden again when the page is reloaded.

When MQTT is used without Home Assistant (e.g. with ioBroker), the value is always published if the meter sends it.

To have the sensor enabled in Home Assistant and visible in the web interface from the start, remove `disabled_by_default: true` from `cooling_energy` in `packages/sensostar_base.yaml` before the device is added to Home Assistant.

### 7. Additional values (optional)

Besides the normal readings, the firmware reads these values from the meter:

| Entity | Unit | Option in `sensostar_base.yaml` | Item ID |
|--------|------|--------|---------|
| **SensoStar Max Power** | W | `max_power` | `0x11` |
| **SensoStar Max Flow** | m³/h | `max_flow` | `0x10` |
| **SensoStar Max Flow Temperature** | °C | `max_temperature_flow` | `0x12` |
| **SensoStar Max Return Temperature** | °C | `max_temperature_return` | `0x13` |
| **SensoStar Max Temperature Difference** | °C | `max_temperature_diff` | `0x14` |
| **SensoStar Due Date** | date | `due_date` (text) | `0x15` |
| **SensoStar Due Date Energy** | kWh | `due_date_energy` | `0x16` |
| **SensoStar Due Date Volume** | m³ | `due_date_volume` | `0x18` |
| **SensoStar Operating Days** | d | `operating_days` | `0x0A` |
| **SensoStar Serial Number** | – | `serial_number` (text) | `0x00` |
| **SensoStar Meter Time** | date and time | `meter_time` (text) | `0x01` |

The due-date values are the readings the meter stored on its last due date (billing date).

> **Compatibility:** The item IDs were determined on a SensoStar U. Other meters may not provide all of these values; the entities concerned then stay without a value. The normal readings are not affected.

**Showing the values:** Like the cooling energy sensor, these entities are disabled by default in Home Assistant and hidden in the web interface. Enable them in Home Assistant or click **Show All** in the web interface, as described in [Combined heat/cooling meters](#6-combined-heatcooling-meters-optional). When MQTT is used without Home Assistant (e.g. with ioBroker), the values are always published.

**When the values are read:** These values change rarely, so they are read once after startup and then every 24 hours. The firmware requests one value after each normal readout, so with the default `update_interval` of 10 s all values are available about 2 minutes after startup. A new maximum may therefore appear up to a day later, and **SensoStar Meter Time** shows the meter clock at the time of the last reading, not a running clock. To read the values immediately, restart the module (**Reboot** button).

A failed request is repeated up to 3 times. If it still fails, the value is requested again the next day.

Both settings can be changed by adding these options to the existing `SensoStar_MBus:` block in `packages/sensostar_base.yaml`:

```yaml
SensoStar_MBus:
  # ... existing options ...
  extended_update_interval: 24h   # time between two readings (default 24h, 1 min to 30 days)
  extended_max_retries: 3         # retries per value (default 3, 0 to 10)
```

Values that are not needed can be removed from the `sensor:` and `text_sensor:` sections of the same file. Only configured values are requested from the meter.

### 8. Switching off the Home Assistant API (optional)

If the module is only used via MQTT (e.g. with ioBroker), the native ESPHome API can be switched off with **6. Home Assistant API** in the web interface. It is on by default. The module restarts about 2 seconds after the change, and the setting is kept across reboots and updates.

While the API is off:

- Port 6053 is closed, and the entities of the ESPHome integration in Home Assistant are unavailable
- The restart every 10 hours without a Home Assistant connection no longer occurs
- MQTT, the web interface and OTA updates keep working
- `esphome logs` over the network no longer works via the API
- Home Assistant may still discover the module as a new ESPHome device, but adding it fails

The switch is only available in the web interface, not in Home Assistant or via MQTT. To use the API again, switch it back on there.

---

## 📦 Repository Contents

| Path | Description |
|------|-------------|
| `components/SensoStar_MBus/` | Custom ESPHome component for M-Bus communication |
| `packages/sensostar_base.yaml` | Shared base: sensors, MQTT, scripts, LED outputs |
| `packages/sensostar_wifi.yaml` | WiFi connectivity module |
| `packages/sensostar_eth.yaml` | Wired LAN (W5500) connectivity module |
| `packages/sensostar_eth_wifi.yaml` | Wired LAN (W5500) + WiFi fallback connectivity module |
| `sensostar_black.yaml` | Device file: Black PCB, ESP32-S3, WiFi |
| `sensostar_red.yaml` | Device file: Red PCB, ESP32-C6, WiFi |
| `sensostar_white_WLAN.yaml` | Device file: white PCB, ESP32-C6, WiFi |
| `sensostar_white_LAN.yaml` | Device file: white PCB, ESP32-C6, Wired LAN |
| `sensostar_white_LAN_WLAN.yaml` | Device file: white PCB, ESP32-C6, Wired LAN + WiFi fallback |
| `Documentation/` | Installation notes for the meter (PDF, German) |
| `Housing_LAN/` | STL files of the housing for the LAN board |
| `.github/workflows/release.yml` | Builds the release binaries |

---

## 🔐 Security Note

This repository **does not** contain any private configuration, and the firmware needs none at build time:

- WiFi credentials are entered via the captive portal (AP **Sensostar**) and stored on the device
- MQTT broker settings are entered via the web interface or Home Assistant (password: web interface only) and stored in NVS
- The MQTT password is not published via MQTT or the Home Assistant API and is not logged

No `secrets.yaml` is required to build or flash the firmware.

---

## 📫 Contact

Maintained by **STB3**  
For issues or feature requests, open an issue in the [GitHub repository](https://github.com/STB3/esphome-sensostar/issues).

---

## 📝 License

This project is open-source and licensed under the MIT License.
