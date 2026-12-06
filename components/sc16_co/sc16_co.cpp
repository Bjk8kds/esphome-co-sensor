#include "sc16_co.h"
#include "esphome/core/log.h"

namespace esphome {
namespace sc16_co {

static const char *const TAG = "sc16_co";

// Q&A read command (datasheet section 2). The first one also turns off active upload;
// active upload only comes back after a power cycle of the module.
const uint8_t SC16COSensor::CMD_READ_DATA[9] = {0xFF, 0x01, 0x86, 0x00, 0x00, 0x00, 0x00, 0x00, 0x79};

void SC16COSensor::setup() {
  ESP_LOGCONFIG(TAG, "Setting up SC16-CO...");
  this->buffer_index_ = 0;

  // Clear UART buffer
  while (this->available()) {
    uint8_t dummy;
    this->read_byte(&dummy);
  }

  // No mode command is needed: the module powers on in active upload mode (1 frame/s)
  // and switches to Q&A mode on the first read command.
  if (this->qa_mode_enabled_) {
    ESP_LOGCONFIG(TAG, "SC16-CO in Q&A mode (update_interval: %" PRIu32 "s)", this->update_interval_ / 1000);
  } else {
    ESP_LOGCONFIG(TAG, "SC16-CO in Initiative mode (real-time data)");
  }

  this->preheating_ = true;
  this->preheat_start_ = millis();
  ESP_LOGCONFIG(TAG, "Waiting 3 minutes for sensor pre-heating...");
}

void SC16COSensor::loop() {
  // Discard data during pre-heating
  if (this->preheating_) {
    if (millis() - this->preheat_start_ < PREHEAT_TIME_MS) {
      while (this->available()) {
        uint8_t dummy;
        this->read_byte(&dummy);
      }
      return;
    }
    this->preheating_ = false;
    this->buffer_index_ = 0;
    this->last_transmission_ = millis();  // start the no-data timer now
    ESP_LOGI(TAG, "Sensor pre-heating complete");
  }

  // Send Q&A command periodically if Q&A mode is enabled
  if (this->qa_mode_enabled_) {
    if (!this->request_sent_ || millis() - this->last_request_ >= this->update_interval_) {
      ESP_LOGD(TAG, "Sending Q&A read command");

      // Clear buffer before sending command
      while (this->available()) {
        uint8_t dummy;
        this->read_byte(&dummy);
      }
      this->buffer_index_ = 0;

      this->send_command_(CMD_READ_DATA, 9);
      this->last_request_ = millis();
      this->request_sent_ = true;
    }
  }

  // Always read incoming data
  while (this->available()) {
    uint8_t byte;
    this->read_byte(&byte);

    // Sync to start byte
    if (this->buffer_index_ == 0 && byte != START_BYTE) {
      continue;
    }

    this->buffer_[this->buffer_index_++] = byte;

    // Active upload frames and Q&A answers share the same format (Table 4 and 5):
    // Byte1 = gas name (0x18)
    if (this->buffer_index_ == 2 && this->buffer_[1] != GAS_NAME_CO) {
      ESP_LOGV(TAG, "Unexpected gas name byte: %02X", this->buffer_[1]);
      this->buffer_index_ = 0;
      continue;
    }

    // Process packet once complete
    if (this->buffer_index_ >= 9) {
      if (this->validate_checksum_(this->buffer_)) {
        this->parse_data_(this->buffer_);
      } else {
        ESP_LOGW(TAG, "Checksum mismatch");
      }
      this->buffer_index_ = 0;
    }
  }

  this->check_no_data_();
}

void SC16COSensor::check_no_data_() {
  uint32_t timeout = NO_DATA_TIMEOUT_MS;
  if (this->qa_mode_enabled_) {
    timeout += this->update_interval_;
  }

  if (millis() - this->last_transmission_ < timeout) {
    return;
  }

  if (!this->no_data_warned_) {
    if (this->qa_mode_enabled_) {
      ESP_LOGW(TAG, "No response to Q&A requests. Check wiring (ESP TX -> sensor RXD) and power");
    } else {
      // A module left in Q&A mode (e.g. by an earlier configuration) stays there until power cycled
      ESP_LOGW(TAG, "No data received. If Q&A mode was used before, power cycle the SC16-CO "
                    "to restore active upload. Otherwise check wiring and power");
    }
    this->status_set_warning();
    this->no_data_warned_ = true;
  }
}

void SC16COSensor::parse_data_(const uint8_t *data) {
  ESP_LOGV(TAG, "Frame: %02X %02X %02X %02X %02X %02X %02X %02X %02X", data[0], data[1], data[2], data[3], data[4],
           data[5], data[6], data[7], data[8]);

  this->last_transmission_ = millis();
  if (this->no_data_warned_) {
    this->status_clear_warning();
    this->no_data_warned_ = false;
  }

  // Byte4-5 = gas concentration (integer ppm), Byte6-7 = alarm concentration (ppm)
  uint16_t co_concentration = (uint16_t(data[4]) << 8) | data[5];
  uint16_t alarm_threshold = (uint16_t(data[6]) << 8) | data[7];

  if (co_concentration > MAX_RANGE_PPM) {
    ESP_LOGW(TAG, "CO value out of range: %u ppm", (unsigned) co_concentration);
    return;
  }

  ESP_LOGD(TAG, "CO: %u ppm, Alarm threshold: %u ppm", (unsigned) co_concentration, (unsigned) alarm_threshold);

  // Update sensors
  if (this->co_sensor_ != nullptr) {
    this->co_sensor_->publish_state(co_concentration);
  }

  // The threshold rarely changes: only publish when it does
  if (this->alarm_threshold_sensor_ != nullptr &&
      (!this->alarm_threshold_sensor_->has_state() || this->alarm_threshold_sensor_->state != alarm_threshold)) {
    this->alarm_threshold_sensor_->publish_state(alarm_threshold);
  }
}

bool SC16COSensor::validate_checksum_(const uint8_t *data) {
  // Checksum = (~(byte1 + byte2 + ... + byte7)) + 1
  uint8_t sum = 0;
  for (int i = 1; i < 8; i++) {
    sum += data[i];
  }
  uint8_t calculated = (~sum) + 1;
  bool valid = (calculated == data[8]);

  if (!valid) {
    ESP_LOGV(TAG, "Checksum calc: %02X, received: %02X", calculated, data[8]);
  }

  return valid;
}

void SC16COSensor::send_command_(const uint8_t *command, uint8_t length) {
  this->write_array(command, length);
  this->flush();
  ESP_LOGV(TAG, "Command sent: %02X %02X %02X ... %02X", command[0], command[1], command[2], command[8]);
}

void SC16COSensor::dump_config() {
  ESP_LOGCONFIG(TAG, "SC16-CO Carbon Monoxide Sensor:");
  if (this->qa_mode_enabled_) {
    ESP_LOGCONFIG(TAG, "  Mode: Q&A (update_interval: %" PRIu32 "s)", this->update_interval_ / 1000);
  } else {
    ESP_LOGCONFIG(TAG, "  Mode: Initiative (real-time)");
  }
  LOG_SENSOR("  ", "CO", this->co_sensor_);
  LOG_SENSOR("  ", "Alarm Threshold", this->alarm_threshold_sensor_);
}

float SC16COSensor::get_setup_priority() const { return setup_priority::DATA; }

}  // namespace sc16_co
}  // namespace esphome
