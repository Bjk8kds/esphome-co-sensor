#pragma once

#include "esphome/core/component.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/uart/uart.h"

namespace esphome {
namespace gb5141_co {

enum GB5141COMode {
  MODE_PASSIVE = 0,  // Active upload mode (factory default)
  MODE_QA = 1        // Query-response mode
};

// QA state machine states
enum QAState {
  QA_IDLE,
  QA_READ_SENT
};

class GB5141COSensor : public Component, public uart::UARTDevice {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override;

  void set_co_sensor(sensor::Sensor *co_sensor) { co_sensor_ = co_sensor; }
  void set_mode(GB5141COMode mode) { mode_ = mode; }
  void set_update_interval(uint32_t interval) { update_interval_ = interval; }

 protected:
  // Buffer for passive mode (9 bytes)
  uint8_t passive_buffer_[9];
  uint8_t passive_index_{0};
  // Buffer for Q&A mode (9 bytes)
  uint8_t qa_buffer_[9];
  uint8_t qa_index_{0};

  // Sensor pointer
  sensor::Sensor *co_sensor_{nullptr};

  GB5141COMode mode_{MODE_PASSIVE};
  uint32_t update_interval_{60000};  // 60 seconds default
  uint32_t last_request_{0};
  bool first_request_{true};

  // Warm-up tracking (datasheet Table 1: warm-up time 5 s)
  bool warming_up_{false};
  uint32_t warmup_start_{0};

  // QA mode state machine
  QAState qa_state_{QA_IDLE};
  uint32_t qa_timer_{0};

  // Constants
  static const uint8_t START_BYTE = 0xFF;
  static const uint8_t GAS_NAME_CO = 0x17;  // Byte1
  static const uint32_t WARMUP_TIME_MS = 5000;
  static const uint16_t MAX_RANGE_RAW = 9999;  // 0-999.9 ppm (raw value / 10)

  // Commands (9 bytes)
  static const uint8_t CMD_READ_DATA[9];
  static const uint8_t CMD_SET_QA_MODE[9];
  static const uint8_t CMD_SET_PASSIVE_MODE[9];

  // Functions
  bool validate_checksum_(const uint8_t *data);
  void parse_data_(const uint8_t *data, const char *mode);
  void send_command_(const uint8_t *command, uint8_t length);
};

}  // namespace gb5141_co
}  // namespace esphome
