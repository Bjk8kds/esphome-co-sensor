#include "gb5141_co.h"
#include "esphome/core/log.h"

namespace esphome {
namespace gb5141_co {

static const char *const TAG = "gb5141_co";

// Commands (9 bytes each), from the GB5141-CO manual V1.2 (Table 4, 6, 7)
const uint8_t GB5141COSensor::CMD_READ_DATA[9] = {0xFF, 0x01, 0x86, 0x00, 0x00, 0x00, 0x00, 0x00, 0x79};
const uint8_t GB5141COSensor::CMD_SET_QA_MODE[9] = {0xFF, 0x01, 0x78, 0x41, 0x00, 0x00, 0x00, 0x00, 0x46};
const uint8_t GB5141COSensor::CMD_SET_PASSIVE_MODE[9] = {0xFF, 0x01, 0x78, 0x40, 0x00, 0x00, 0x00, 0x00, 0x47};

void GB5141COSensor::setup() {
  ESP_LOGCONFIG(TAG, "Setting up GB5141-CO...");
  this->passive_index_ = 0;
  this->qa_index_ = 0;
  this->warming_up_ = true;
  this->warmup_start_ = millis();

  // Clear UART buffer
  while (this->available()) {
    uint8_t dummy;
    this->read_byte(&dummy);
  }

  // Set operating mode
  if (this->mode_ == MODE_QA) {
    ESP_LOGCONFIG(TAG, "Setting GB5141-CO to Q&A mode");
    this->send_command_(CMD_SET_QA_MODE, 9);
  } else {
    ESP_LOGCONFIG(TAG, "Setting GB5141-CO to active upload (passive) mode");
    this->send_command_(CMD_SET_PASSIVE_MODE, 9);
  }

  ESP_LOGCONFIG(TAG, "Waiting 5 seconds for sensor warm-up...");
}

void GB5141COSensor::loop() {
  // Warm-up period (5 seconds for GB5141-CO)
  if (this->warming_up_) {
    if (millis() - this->warmup_start_ < WARMUP_TIME_MS) {
      // During warm-up, clear buffer to prevent old data
      while (this->available()) {
        uint8_t dummy;
        this->read_byte(&dummy);
      }
      return;
    }
    this->warming_up_ = false;
    ESP_LOGI(TAG, "Sensor warm-up complete");
    this->passive_index_ = 0;
  }

  if (this->mode_ == MODE_QA) {
    // Q&A Mode State Machine
    switch (this->qa_state_) {
      case QA_IDLE:
        // First request right after warm-up, then every update_interval
        if (this->first_request_ || millis() - this->last_request_ >= this->update_interval_) {
          while (this->available()) {
            uint8_t d;
            this->read_byte(&d);
          }  // flush
          this->send_command_(CMD_READ_DATA, 9);
          this->first_request_ = false;
          this->last_request_ = millis();
          this->qa_timer_ = millis();
          this->qa_index_ = 0;
          this->qa_state_ = QA_READ_SENT;
        }
        break;

      case QA_READ_SENT:
        while (this->available() && this->qa_index_ < 9) {
          uint8_t b;
          this->read_byte(&b);
          if (this->qa_index_ == 0 && b != START_BYTE)
            continue;
          this->qa_buffer_[this->qa_index_++] = b;
        }
        if (this->qa_index_ == 9) {
          if (!this->validate_checksum_(this->qa_buffer_)) {
            ESP_LOGW(TAG, "QA: checksum mismatch");
          } else if (this->qa_buffer_[1] != GAS_NAME_CO) {
            // The manual gives the same format as active upload (Byte1 = 0x17).
            // Log anything else so the real answer format can be checked on hardware.
            ESP_LOGW(TAG, "QA: unexpected response format: %02X %02X %02X %02X %02X %02X %02X %02X %02X",
                     this->qa_buffer_[0], this->qa_buffer_[1], this->qa_buffer_[2], this->qa_buffer_[3],
                     this->qa_buffer_[4], this->qa_buffer_[5], this->qa_buffer_[6], this->qa_buffer_[7],
                     this->qa_buffer_[8]);
          } else {
            this->parse_data_(this->qa_buffer_, "Q&A");
          }
          this->qa_state_ = QA_IDLE;
        } else if (millis() - this->qa_timer_ >= 3000) {
          ESP_LOGW(TAG, "QA: response timeout");
          this->qa_state_ = QA_IDLE;
        }
        break;
    }
    return;
  }

  // Passive (active upload) Mode
  while (this->available()) {
    uint8_t byte;
    this->read_byte(&byte);

    // Sync to start byte
    if (this->passive_index_ == 0 && byte != START_BYTE) {
      continue;
    }

    this->passive_buffer_[this->passive_index_++] = byte;

    // Check if we have complete packet
    if (this->passive_index_ >= 9) {
      if (this->passive_buffer_[1] == GAS_NAME_CO) {
        if (this->validate_checksum_(this->passive_buffer_)) {
          this->parse_data_(this->passive_buffer_, "Passive");
        } else {
          ESP_LOGW(TAG, "Passive: checksum mismatch");
        }
      } else {
        ESP_LOGV(TAG, "Passive: unexpected gas name byte: %02X", this->passive_buffer_[1]);
      }
      this->passive_index_ = 0;
    }
  }
}

void GB5141COSensor::parse_data_(const uint8_t *data, const char *mode) {
  ESP_LOGV(TAG, "%s raw data: %02X %02X %02X %02X %02X %02X %02X %02X %02X", mode, data[0], data[1], data[2],
           data[3], data[4], data[5], data[6], data[7], data[8]);

  // Gas concentration (ppm) = (Byte4 * 256 + Byte5) / 10
  uint16_t raw_value = (uint16_t(data[4]) << 8) | data[5];
  float co_concentration = raw_value * 0.1f;

  ESP_LOGD(TAG, "%s mode - CO: %.1f ppm", mode, co_concentration);

  // Compare the raw value to avoid float rounding at the 999.9 ppm limit
  if (raw_value > MAX_RANGE_RAW) {
    ESP_LOGW(TAG, "CO value out of range (>999.9 ppm), ignoring");
    return;
  }

  if (this->co_sensor_ != nullptr) {
    this->co_sensor_->publish_state(co_concentration);
  }
}

bool GB5141COSensor::validate_checksum_(const uint8_t *data) {
  // Checksum = (~(byte1 + byte2 + ... + byte7)) + 1
  uint8_t sum = 0;
  for (int i = 1; i < 8; i++) {
    sum += data[i];
  }
  uint8_t calculated = (~sum) + 1;
  return (calculated == data[8]);
}

void GB5141COSensor::send_command_(const uint8_t *command, uint8_t length) {
  this->write_array(command, length);
  this->flush();
  ESP_LOGV(TAG, "Command sent: %02X %02X %02X %02X ... %02X", command[0], command[1], command[2], command[3],
           command[8]);
}

void GB5141COSensor::dump_config() {
  ESP_LOGCONFIG(TAG, "GB5141-CO Carbon Monoxide Sensor:");
  ESP_LOGCONFIG(TAG, "  Mode: %s", this->mode_ == MODE_QA ? "Q&A" : "Passive");
  if (this->mode_ == MODE_QA) {
    ESP_LOGCONFIG(TAG, "  Update Interval: %" PRIu32 " ms", this->update_interval_);
  }
  LOG_SENSOR("  ", "CO", this->co_sensor_);
}

float GB5141COSensor::get_setup_priority() const { return setup_priority::DATA; }

}  // namespace gb5141_co
}  // namespace esphome
