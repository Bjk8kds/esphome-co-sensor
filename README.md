# ESPHome CO Sensors

[![ESPHome](https://img.shields.io/badge/ESPHome-Compatible-blue.svg)](https://esphome.io/)
[![License: MIT](https://img.shields.io/badge/License-MIT-darkred.svg)](https://opensource.org/licenses/MIT)

ESPHome external components for OEM electrochemical carbon monoxide (CO) sensor modules.

> 🟢 **NB**: For Winsen CO modules (ZE07-CO, ZE15-CO, ZE730-CO), see [esphome-winsen-co-sensor](https://github.com/Bjk8kds/esphome-winsen-co-sensor).

> ⚠️ **Accuracy**: these low-cost modules use unbranded sensor elements. In tests against Winsen
> sensors, they responded less reliably, and results may differ per module.
> Do not use them as a life-safety CO alarm.

## Supported Sensors

<img src="docs/sc16-co.jpg" alt="SC16-CO" height="200"><img src="docs/gw31-co.jpg" alt="GW31-CO" height="200"><img src="docs/gb5141-co.jpg" alt="GB5141-CO" height="200">

| Sensor | Range | Resolution | Status | Component |
|--------|-------|------------|--------|-----------|
| **SC16-CO** | 0-1000 ppm (extendable to 2000) | 1 ppm | ✅ Tested | `sc16_co` |
| **GW31-CO** | 0-1000.0 ppm | 0.1 ppm | ✅ Tested | `gw31_co` |
| **GB5141-CO** | 0-999.9 ppm | 0.1 ppm | ✅ Tested | `gb5141_co` |

> ℹ️ **SC16-CO range**: the datasheet only states "0-1000 ppm (extendable to 2000)", without
> explaining how the range is extended, there is no UART command for it. The `sc16_co`
> component accepts values up to 2000 ppm, so readings above 1000 ppm on a standard module
> are outside its rated range.

## Features

- 📊 **Carbon Monoxide (CO)** measurement in ppm
- 🔄 **Automatic mode selection** based on configuration (SC16-CO)
- 🔄 **Dual mode support** for GW31-CO and GB5141-CO (Passive/Q&A modes)
- 🧪 **Fresh-air calibration action** (GW31-CO)
- 🏠 **Home Assistant** integration ready
- 📡 **UART communication** at 9600 baud
- 🎯 **Resolution**: 1 ppm (SC16-CO), 0.1 ppm (GW31-CO, GB5141-CO)

## Installation

### External Component

```yaml
external_components:
  - source: github://Bjk8kds/esphome-co-sensor
    components: [ sc16_co, gw31_co, gb5141_co ]
```

> ℹ️ Developed and compiled with ESPHome 2026.11.2. The `gw31_co.calibrate` action needs ESPHome 2026.3.0 or newer.

### Local Installation

1. Copy the `components/sc16_co`, `components/gw31_co` or `components/gb5141_co` folder to your ESPHome configuration directory
2. Use the component in your YAML configuration

## Wiring

All three modules use the same pin layout, with a **2.0 mm pin pitch** (not 2.54 mm, so they do not fit a breadboard directly).

### SC16-CO

| SC16-CO Pin | ESP32 Pin | Function |
|-------------|-----------|----------|
| PIN 1 | 5V | Power Supply (4.2-5.5V DC) |
| PIN 2 | GPIO16 | TX → ESP RX |
| PIN 3 | GPIO17 | RX ← ESP TX (for Q&A mode) |
| PIN 4 | GND | Ground |
| PIN 5 | - | PWM or alarm output (factory setting), not used by the component |

### GW31-CO

| GW31-CO Pin | ESP32 Pin | Function |
|-------------|-----------|----------|
| PIN 1 | 5V | Power Supply (3.7-5.5V DC) |
| PIN 2 | GPIO16 | TX → ESP RX (3.3V level) |
| PIN 3 | GPIO17 | RX ← ESP TX (3.3V level) |
| PIN 4 | GND | Ground |
| PIN 5 | - | No connection |

### GB5141-CO

| GB5141-CO Pin | ESP32 Pin | Function |
|---------------|-----------|----------|
| PIN 1 | 5V | Power Supply (3.7-5.5V DC) |
| PIN 2 | GPIO16 | TX → ESP RX (3.3V level) |
| PIN 3 | GPIO17 | RX ← ESP TX (3.3V level or left floating) |
| PIN 4 | GND | Ground |
| PIN 5 | - | No connection (marked TEST on the PCB) |

> ⚠️ **Supply voltage (SC16-CO)**: the datasheet gives 4.2-5.5V in the specification table
> and 3.7-5.5V in the pin table. Use 4.2V as the minimum.

> ⚠️ **UART level (SC16-CO)**: the specification table says 3.3V level, while the pin table
> says 0-3V. Sensor TX → ESP RX is fine either way. If you only use Initiative mode,
> you can leave ESP TX disconnected.

> ⚠️ **GW31-CO / GB5141-CO**: the component sends the mode command at boot, so connect
> ESP TX → sensor RX even in Passive mode. Without TX, Passive mode assumes the module
> is in its factory default active upload mode.

## Configuration

### SC16-CO

The component **automatically selects the operating mode** based on your configuration.
No mode command exists: the module powers on in active upload mode, and the first read command switches it to Q&A mode.

#### Real-time Monitoring (Initiative Mode)
**No `update_interval`** = Receives data about every 2 seconds, as measured on a real module (the datasheet says 1 second)

```yaml
sensor:
  - platform: sc16_co
    co:
      name: "Carbon Monoxide"
```

#### Periodic Monitoring (Q&A Mode)
**With `update_interval`** = Requests data at specified intervals

```yaml
sensor:
  - platform: sc16_co
    update_interval: 60s  # Minimum 5s, enables Q&A mode
    co:
      name: "Carbon Monoxide"
```

> ⚠️ Once in Q&A mode, the SC16-CO **stays in Q&A mode until it is power cycled**.
> There is no command to switch back to active upload. If you remove `update_interval`
> after using Q&A mode, power cycle the module (restarting the ESP is not enough).

> ℹ️ The alarm output on PIN 5 (and its UART set point command) is not supported. Per the seller's
> datasheet it is a custom option for bulk orders, modules without it report `0xFFFF` as alarm
> set point (Byte6-7), which you can still see in the raw frames at `VERBOSE` log level.

### GW31-CO

GW31-CO requires **explicit mode selection**:

#### Passive Mode (Default)
```yaml
sensor:
  - platform: gw31_co
    mode: PASSIVE  # Continuous data about every 0.5s (datasheet: 0.55s)
    co:
      name: "Carbon Monoxide"
```

#### Q&A Mode
```yaml
sensor:
  - platform: gw31_co
    mode: QA
    update_interval: 60s  # Minimum 5s, default 60s
    co:
      name: "Carbon Monoxide"
```

#### Fresh-air Calibration

The `gw31_co.calibrate` action sends the module's fresh-air calibration command.
Per the manual, use it when readings drift (for example after pressure stress or strong vibration),
**after keeping the sensor in clean air for at least 5 minutes**. The module completes the calibration
within 5 seconds, readings are ignored during that time.

```yaml
sensor:
  - platform: gw31_co
    id: gw31_sensor
    co:
      name: "Carbon Monoxide"

button:
  - platform: template
    name: "CO Calibrate"
    on_press:
      - gw31_co.calibrate: gw31_sensor
```

### GB5141-CO

GB5141-CO uses the same protocol as GW31-CO and requires **explicit mode selection**.
It has no calibration command.

> ⚠️ **Sensor element**: the module may ship with the CO element separate from the board.
> Insert it into the coin holder with the flat side up, facing the clip marked "+".
> Keep the module powered continuously after the first install, see the note under
> [Operating Modes Comparison](#operating-modes-comparison).

#### Passive Mode (Default)
```yaml
sensor:
  - platform: gb5141_co
    mode: PASSIVE  # Continuous data about every 1.3s (datasheet: 0.55s)
    co:
      name: "Carbon Monoxide"
```

#### Q&A Mode
```yaml
sensor:
  - platform: gb5141_co
    mode: QA
    update_interval: 60s  # Minimum 5s, default 60s
    co:
      name: "Carbon Monoxide"
```

> ℹ️ In Passive mode, both components publish a value at every frame:
> - **GW31-CO**: about every 0.5s, as measured on a real module (the datasheet says 0.55s).
> - **GB5141-CO**: about every 1.3s, as measured on a real module (the datasheet says 0.55s).
>
> To reduce the update rate in Home Assistant, add a filter such as `throttle_average: 10s` to `co`.

## Configuration Parameters

### SC16-CO

| Parameter | Type | Default | Description |
|-----------|------|---------|-------------|
| `update_interval` | time | - | If set (≥5s): Q&A mode<br>If not set: Initiative mode |
| `co` | sensor | - | CO concentration sensor |
| `uart_id` | id | - | UART bus ID |

### GW31-CO

| Parameter | Type | Default | Description |
|-----------|------|---------|-------------|
| `mode` | string | `PASSIVE` | Operating mode: `PASSIVE` or `QA` |
| `update_interval` | time | `60s` | Update interval for Q&A mode (≥5s) |
| `co` | sensor | - | CO concentration sensor |
| `uart_id` | id | - | UART bus ID |

| Action | Description |
|--------|-------------|
| `gw31_co.calibrate` | Fresh-air calibration (sensor in clean air for ≥5 min first) |

### GB5141-CO

| Parameter | Type | Default | Description |
|-----------|------|---------|-------------|
| `mode` | string | `PASSIVE` | Operating mode: `PASSIVE` or `QA` |
| `update_interval` | time | `60s` | Update interval for Q&A mode (≥5s) |
| `co` | sensor | - | CO concentration sensor |
| `uart_id` | id | - | UART bus ID |

## Operating Modes Comparison

| Feature | SC16-CO | GW31-CO | GB5141-CO |
|---------|---------|---------|-----------|
| **Mode Selection** | Automatic (based on `update_interval`) | Explicit (`mode` parameter) | Explicit (`mode` parameter) |
| **Initiative/Passive Mode** | ✅ About every 2s (datasheet: 1s) | ✅ About every 0.5s (datasheet: 0.55s) | ✅ About every 1.3s (datasheet: 0.55s) |
| **Q&A Mode** | ✅ Supported | ✅ Supported | ✅ Supported |
| **Min Q&A Interval** | 5 seconds | 5 seconds | 5 seconds |
| **Back to Initiative/Passive** | ❌ Power cycle only | ✅ By command | ✅ By command |
| **Calibration** | ❌ Not available | ✅ `gw31_co.calibrate` | ❌ Not available |
| **Warm-up Time** | ≤3 minutes | 10 seconds | 5 seconds |
| **First-use Burn-in** | Not specified | ≥48 hours | Not specified |

> ℹ️ Readings are ignored during the warm-up time after boot.

> ℹ️ **GB5141-CO**: the datasheet does not specify a first-use burn-in. On the tested module,
> readings stayed slightly above zero (0.2-0.7 ppm in clean air) after the first power-up and
> settled at 0.0-0.1 ppm after a few hours of continuous operation. The time may differ per module.

> ℹ️ **GB5141-CO (observed)**: In clean air, the reading may alternate between 0.0 and 0.1 ppm.
> If you prefer 0 ppm, add a filter in your YAML: `- lambda: return x <= 0.1 ? 0.0f : x;`

## Examples

### Basic Configuration
```yaml
# SC16-CO - Real-time monitoring
sensor:
  - platform: sc16_co
    co:
      name: "CO Level"

# GW31-CO - Real-time monitoring
sensor:
  - platform: gw31_co
    co:
      name: "CO Level"

# GB5141-CO - Real-time monitoring
sensor:
  - platform: gb5141_co
    co:
      name: "CO Level"
```

### Q&A Mode
```yaml
# SC16-CO - Q&A mode
sensor:
  - platform: sc16_co
    update_interval: 60s
    co:
      name: "CO Level"

# GW31-CO - Q&A mode
sensor:
  - platform: gw31_co
    mode: QA
    update_interval: 60s
    co:
      name: "CO Level"

# GB5141-CO - Q&A mode
sensor:
  - platform: gb5141_co
    mode: QA
    update_interval: 60s
    co:
      name: "CO Level"
```

### Advanced Monitoring with Alerts
```yaml
sensor:
  - platform: gb5141_co
    co:
      name: "Indoor CO"
      id: co_indoor
      filters:
        - throttle_average: 10s
      on_value_range:
        - above: 30
          then:
            - logger.log:
                level: WARN
                format: "CO level elevated: %.1f ppm"
                args: ['x']
        - above: 50
          then:
            - logger.log:
                level: ERROR
                format: "DANGER! CO level: %.1f ppm"
                args: ['x']

binary_sensor:
  - platform: template
    name: "CO Alarm"
    lambda: |-
      return id(co_indoor).state > 50;
    device_class: gas
```
> ⚠️ The thresholds above are illustrative. These examples are for monitoring/automation only and are not a substitute for a certified CO alarm.

## Troubleshooting

### No Data Received
- Check power supply (4.2-5.5V for SC16-CO, 3.7-5.5V for GW31-CO/GB5141-CO)
- Verify UART connections
- Ensure 9600 baud rate
- Allow sensor warm-up time (3min for SC16-CO, 10s for GW31-CO, 5s for GB5141-CO)
- **SC16-CO**: if Q&A mode was used before, power cycle the module to restore active upload (the log shows a warning after 10s without data)

### Mode Issues
- **SC16-CO**: Check if `update_interval` is set correctly
- **GW31-CO / GB5141-CO**: Verify `mode` parameter and TX connection

### Non-zero Readings in Clean Air
- **GB5141-CO**: small readings (below 1 ppm) right after the first power-up are expected.
  Keep the module powered for a few hours, avoid power cycling it repeatedly during this time.
- **GB5141-CO**: in clean air, the reading may alternate between 0.0 and 0.1 ppm (the 0.1 ppm
  resolution step). If you prefer 0 ppm, add a filter: `- lambda: return x <= 0.1 ? 0.0f : x;`

### Debug Logging
Raw frames and sent commands are logged at `VERBOSE` level:
```yaml
logger:
  level: VERBOSE
```

## Documentation

- [SC16-CO Datasheet (PDF)](docs/SC16-CO-datasheet.pdf)
- [GW31-CO Datasheet (PDF)](docs/GW31-CO+instruction+manual.pdf)
- [GB5141-CO Datasheet (PDF, Chinese)](docs/GB5141-CO-999.9模组V1.2.pdf)

> ℹ️ The datasheets are the property of their respective manufacturers and are not covered by this repository's MIT license.

## Contributing

Contributions welcome! Especially for:
- Test reports with real modules
- Additional CO sensor modules
- Documentation improvements

## License

MIT License - see [LICENSE](LICENSE) file for details.

## Acknowledgments

- ESPHome development team
- Sensor manufacturers for sensor documentation
- Community contributors

## Support

- 📖 [ESPHome Documentation](https://esphome.io/)
- 💬 [Home Assistant Community](https://community.home-assistant.io/)
- 🐛 [Issue Tracker](https://github.com/Bjk8kds/esphome-co-sensor/issues)

---

Made with ❤️ for the ESPHome community
