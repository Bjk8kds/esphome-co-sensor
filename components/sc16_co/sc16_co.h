#pragma once

#include "esphome/core/component.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/uart/uart.h"

namespace esphome {
namespace sc16_co {

class SC16COSensor : public Component, public uart::UARTDevice {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override;

  void set_co_sensor(sensor::Sensor *co_sensor) { co_sensor_ = co_sensor; }
  void set_alarm_threshold_sensor(sensor::Sensor *alarm_threshold) { alarm_threshold_sensor_ = alarm_threshold; }
  void set_update_interval(uint32_t interval) { update_interval_ = interval; }
  void set_qa_mode_enabled(bool enabled) { qa_mode_enabled_ = enabled; }

 protected:
  // Buffer for data (9 bytes)
  uint8_t buffer_[9];
  uint8_t buffer_index_{0};

  // Sensors
  sensor::Sensor *co_sensor_{nullptr};
  sensor::Sensor *alarm_threshold_sensor_{nullptr};

  // Configuration
  bool qa_mode_enabled_{false};      // true if update_interval is set
  uint32_t update_interval_{60000};  // Only used if qa_mode_enabled

  // Pre-heating (datasheet Table 1: warm-up time <= 3 min)
  bool preheating_{false};
  uint32_t preheat_start_{0};

  // Timing
  bool request_sent_{false};
  uint32_t last_request_{0};
  uint32_t last_transmission_{0};
  bool no_data_warned_{false};

  // Constants
  static const uint8_t START_BYTE = 0xFF;
  static const uint8_t GAS_NAME_CO = 0x18;  // Byte1
  static const uint32_t PREHEAT_TIME_MS = 180000;  // 3 minutes
  static const uint32_t NO_DATA_TIMEOUT_MS = 10000;
  static const uint16_t MAX_RANGE_PPM = 2000;  // 0-1000 ppm, extendable to 2000

  // Commands (9 bytes)
  static const uint8_t CMD_READ_DATA[9];

  // Functions
  void check_no_data_();
  bool validate_checksum_(const uint8_t *data);
  void parse_data_(const uint8_t *data);
  void send_command_(const uint8_t *command, uint8_t length);
};

}  // namespace sc16_co
}  // namespace esphome
