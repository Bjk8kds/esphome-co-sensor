# ESPHome CO Sensors

[![ESPHome](https://img.shields.io/badge/ESPHome-Compatible-blue.svg)](https://esphome.io/)
[![License: MIT](https://img.shields.io/badge/License-MIT-darkred.svg)](https://opensource.org/licenses/MIT)

ESPHome external components for electrochemical carbon monoxide (CO) sensors.

## Supported Sensors

<!-- <img src="https://github.com/Bjk8kds/esphome-co-sensor/blob/main/docs/sc16-co.jpg" alt="SC16-CO" height="200"><img src="https://github.com/Bjk8kds/esphome-co-sensor/blob/main/docs/gw31-co.jpg" alt="GW31-CO" height="200"><img src="https://github.com/Bjk8kds/esphome-co-sensor/blob/main/docs/gb5141-co.jpg" alt="GB5141-CO" height="200"> -->

| Sensor | Range | Status | Component |
|--------|-------|--------|-----------|
| **SC16-CO** | ppm | 🔵 Planned | `sc16_co` |
| **GW31-CO** | ppm | 🔵 Planned | `gw31_co` |
| **GB5141-CO** | ppm | 🔵 Planned | `gb5141_co` |

## Features

## Installation

### External Component

```yaml
external_components:
  - source: github://Bjk8kds/esphome-co-sensor
    components: [ sc16_co, gw31_co, gb5141_co ]
```

### Local Installation

## Wiring

## Configuration

## Configuration Parameters

## Operating Modes Comparison

| Feature | SC16-CO | GW31-CO | GB5141-CO |

## Examples

## Troubleshooting

## Documentation

- [SC16-CO Datasheet (PDF)](docs/747547909-Carbon-Mono-Oxide-Sensor-SC16-CO.pdf)
- [GW31-CO Datasheet (PDF)](docs/GW31-CO+instruction+manual.pdf)
- [GB5141-CO Datasheet (PDF)](docs/GB5141-CO-999.9模组V1.2.pdf)

## Contributing

## License

MIT License - see [LICENSE](LICENSE) file for details.

## Acknowledgments

## Support

- 📖 [ESPHome Documentation](https://esphome.io/)
- 💬 [Home Assistant Community](https://community.home-assistant.io/)
- 🐛 [Issue Tracker](https://github.com/Bjk8kds/esphome-co-sensor/issues)

---

Made with ❤️ for the ESPHome community
