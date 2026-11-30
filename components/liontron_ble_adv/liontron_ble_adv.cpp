#include "liontron_ble_adv.h"
#include <algorithm>
#include <cinttypes>
#include "esphome/core/log.h"
#include "esphome/core/helpers.h"

// Fallback for ESPHome < 2026.10.0
#ifndef ESPHOME_LOG_TAG
#define ESPHOME_LOG_TAG(name, tag) static const char *const name = tag
#endif

namespace esphome::liontron_ble_adv {

ESPHOME_LOG_TAG(TAG, "liontron_ble_adv");

// Interval of the offline check
static const uint32_t ONLINE_STATUS_CHECK_INTERVAL = 1000;

static constexpr size_t MAX_HEX_DUMP_BYTES = 32;

static const uint16_t LIONTRON_MANUFACTURER_ID = 0x0211;
static const uint16_t LIONTRON_FIRMWARE_SERVICE_UUID = 0x262A;

static const uint8_t MANUFACTURER_DATA_SIZE = 27;
static const uint8_t SERVICE_DATA_SIZE = 3;

static const uint16_t STATUS_ERRORS_MASK = 0x1FFF;
static const uint16_t STATUS_PIN_CHANGED = 1 << 14;

static const uint8_t ERRORS_SIZE = 13;
static constexpr const char *const ERRORS[ERRORS_SIZE] = {
    "Cell overvoltage",               // 0x00
    "Cell undervoltage",              // 0x01
    "Pack overvoltage",               // 0x02
    "Pack undervoltage",              // 0x03
    "Charging over temperature",      // 0x04
    "Charging under temperature",     // 0x05
    "Discharging over temperature",   // 0x06
    "Discharging under temperature",  // 0x07
    "Charging overcurrent",           // 0x08
    "Discharging overcurrent",        // 0x09
    "Short circuit",                  // 0x0A
    "IC front-end error",             // 0x0B
    "Mosfet Software Lock",           // 0x0C
};

#ifdef USE_ESP32
bool LiontronBleAdv::parse_device(const espbt::ESPBTDevice &device) {
  if (device.address_uint64() != this->address_) {
    return false;
  }

  for (const auto &manufacturer_data : device.get_manufacturer_datas()) {
    if (manufacturer_data.uuid == espbt::ESPBTUUID::from_uint16(LIONTRON_MANUFACTURER_ID)) {
      char hex_buf[format_hex_pretty_size(MAX_HEX_DUMP_BYTES)];
      ESP_LOGVV(TAG, "Manufacturer data received (RSSI %d dBm): %s", device.get_rssi(),
                format_hex_pretty_to(hex_buf, manufacturer_data.data.data(), manufacturer_data.data.size(), '.'));
      this->on_manufacturer_data(manufacturer_data.data);
    }
  }

  for (const auto &service_data : device.get_service_datas()) {
    if (service_data.uuid == espbt::ESPBTUUID::from_uint16(LIONTRON_FIRMWARE_SERVICE_UUID)) {
      this->on_service_data(service_data.data);
    }
  }

  return true;
}
#endif

void LiontronBleAdv::setup() {
  // Also reports the battery offline if it was never seen since boot
  this->set_interval(ONLINE_STATUS_CHECK_INTERVAL, [this]() { this->check_online_status_(); });
}

void LiontronBleAdv::on_manufacturer_data(const std::vector<uint8_t> &data) {
  if (data.size() < MANUFACTURER_DATA_SIZE) {
    ESP_LOGW(TAG, "Invalid manufacturer data size: %zu", data.size());
    return;
  }

  const uint32_t now = millis();
  this->last_advertisement_ = now;
  if (this->online_status_ != OnlineStatus::ONLINE) {
    this->online_status_ = OnlineStatus::ONLINE;
    this->publish_state_(this->online_status_binary_sensor_, true);
  }

  // Publish at most one advertisement per throttle period
  if (!this->publish_pending_ && now - this->last_publish_ < this->throttle_) {
    return;
  }
  this->publish_pending_ = false;
  this->last_publish_ = now;

  auto liontron_get_16bit = [&](size_t i) -> uint16_t {
    return (uint16_t(data[i + 0]) << 8) | (uint16_t(data[i + 1]) << 0);
  };

  char hex_buf[format_hex_pretty_size(MAX_HEX_DUMP_BYTES)];
  ESP_LOGV(TAG, "Decoding manufacturer data: %s", format_hex_pretty_to(hex_buf, data.data(), data.size(), '.'));

  // Byte Len Payload    Description                       Unit  Precision
  //  0    2  0x00 0x00  Unknown
  //  2    2  0x40 0x00  Status                                  bits 0-12 errors, bit 14 PIN changed
  //  4    2  0x28 0xFB  Total voltage + MOSFET status     V     bits 3-15 * 0.01, bit 0 charge, bit 1 discharge
  //  6    2  0x7F 0xB2  Current                           A     (raw - 32767) * 0.01 * scale
  //  8    2  0x28 0x75  Capacity remaining                Ah    0.01 * scale
  // 10    2  0x3F 0x15  Nominal capacity                  Ah    0.01 * scale
  // 12    1  0x80       State of charge                   %     bits 1-7
  // 12    2  0x80 0xAB  Temperature                       °C    bit 0 of byte 12 + bits 3-7 of byte 13, * 2 - 30
  // 13    1  0xAB       Cell count                              bits 0-2, + 1
  // 14    2  0x03 0xF8  Charging cycles                         bits 2-15
  // 15    1  0xF8       Scale of current and capacities         bits 0-1 == 0x03: * 10
  // 16    1  0x00       Unknown
  // 17    8  0xB1 ...   Cell voltages 1-8                 V     (raw * 10 + 1500) * 0.001
  // 25    1  0x25       Software version
  // 26    1  0x80       Advertisement version, chip type        bits 0-3, bits 4-6

  const float scale = (data[15] & 0x03) == 0x03 ? 10.0f : 1.0f;

  const uint16_t status = liontron_get_16bit(2);
  const uint16_t errors_bitmask = status & STATUS_ERRORS_MASK;
  this->publish_state_(this->errors_bitmask_sensor_, (float) errors_bitmask);
  this->publish_state_(this->errors_text_sensor_, this->bitmask_to_string_(ERRORS, ERRORS_SIZE, errors_bitmask));

  // The LIONTRON app treats the PIN of the firmware variants G, P and V as changed. The firmware letter is part of
  // the scan response, so a cleared flag is published only once the firmware version is known.
  if (status & STATUS_PIN_CHANGED) {
    this->publish_state_(this->pin_changed_binary_sensor_, true);
  } else if (this->firmware_version_[0] != 0) {
    const char letter = (char) this->firmware_version_[0];
    this->publish_state_(this->pin_changed_binary_sensor_, letter == 'G' || letter == 'P' || letter == 'V');
  } else {
    // Unknown until the scan response with the firmware version was received, a former state is no longer valid
    this->invalidate_binary_sensor_(this->pin_changed_binary_sensor_);
  }

  const float total_voltage = (liontron_get_16bit(4) >> 3) * 0.01f;
  this->publish_state_(this->total_voltage_sensor_, total_voltage);
  this->publish_state_(this->charging_binary_sensor_, data[5] & 0x01);
  this->publish_state_(this->discharging_binary_sensor_, data[5] & 0x02);

  const float current = ((int32_t) liontron_get_16bit(6) - 32767) * 0.01f * scale;
  const float power = total_voltage * current;
  this->publish_state_(this->current_sensor_, current);
  this->publish_state_(this->power_sensor_, power);
  this->publish_state_(this->charging_power_sensor_, std::max(0.0f, power));               // 500W vs 0W -> 500W
  this->publish_state_(this->discharging_power_sensor_, std::abs(std::min(0.0f, power)));  // -500W vs 0W -> 500W

  this->publish_state_(this->capacity_remaining_sensor_, liontron_get_16bit(8) * 0.01f * scale);
  this->publish_state_(this->nominal_capacity_sensor_, liontron_get_16bit(10) * 0.01f * scale);

  this->publish_state_(this->state_of_charge_sensor_, data[12] >> 1);
  this->publish_state_(this->temperature_sensor_, ((((data[12] & 0x01) << 5) | (data[13] >> 3)) * 2) - 30);

  // The LIONTRON app masks the cycles to 8 bits. The 14 bit value is used here.
  this->publish_state_(this->charging_cycles_sensor_, (data[14] << 6) | (data[15] >> 2));

  const uint8_t cell_count = (data[13] & 0x07) + 1;
  this->publish_state_(this->cell_count_sensor_, cell_count);

  float min_cell_voltage = 100.0f;
  float max_cell_voltage = -100.0f;
  float average_cell_voltage = 0.0f;
  uint8_t min_voltage_cell = 0;
  uint8_t max_voltage_cell = 0;
  for (uint8_t i = 0; i < cell_count; i++) {
    // 10 mV resolution, offset 1.5 V
    const float cell_voltage = (data[17 + i] * 10 + 1500) * 0.001f;
    average_cell_voltage += cell_voltage;
    if (cell_voltage < min_cell_voltage) {
      min_cell_voltage = cell_voltage;
      min_voltage_cell = i + 1;
    }
    if (cell_voltage > max_cell_voltage) {
      max_cell_voltage = cell_voltage;
      max_voltage_cell = i + 1;
    }
    this->publish_state_(this->cells_[i].cell_voltage_sensor_, cell_voltage);
  }
  average_cell_voltage = average_cell_voltage / cell_count;

  this->publish_state_(this->min_cell_voltage_sensor_, min_cell_voltage);
  this->publish_state_(this->max_cell_voltage_sensor_, max_cell_voltage);
  this->publish_state_(this->min_voltage_cell_sensor_, (float) min_voltage_cell);
  this->publish_state_(this->max_voltage_cell_sensor_, (float) max_voltage_cell);
  this->publish_state_(this->delta_cell_voltage_sensor_, max_cell_voltage - min_cell_voltage);
  this->publish_state_(this->average_cell_voltage_sensor_, average_cell_voltage);

  this->publish_state_(this->software_version_sensor_, data[25]);

  ESP_LOGV(TAG, "Advertisement version: %d, chip type: %d", data[26] & 0x0F, (data[26] >> 4) & 0x07);
}

void LiontronBleAdv::on_service_data(const std::vector<uint8_t> &data) {
  if (data.size() < SERVICE_DATA_SIZE) {
    ESP_LOGW(TAG, "Invalid service data size: %zu", data.size());
    return;
  }

  // Part of every scan response, so it is published only if it changed
  if (std::equal(this->firmware_version_.begin(), this->firmware_version_.end(), data.begin())) {
    return;
  }
  std::copy_n(data.begin(), this->firmware_version_.size(), this->firmware_version_.begin());

  char hex_buf[format_hex_pretty_size(MAX_HEX_DUMP_BYTES)];
  ESP_LOGV(TAG, "Decoding service data: %s", format_hex_pretty_to(hex_buf, data.data(), data.size(), '.'));

  // 0x46 0x00 0x3E: "F000.062"
  char firmware_version[16];
  snprintf(firmware_version, sizeof(firmware_version), "%c%03u.%03u", data[0], data[1], data[2]);
  this->publish_state_(this->firmware_version_text_sensor_, firmware_version);
}

void LiontronBleAdv::check_online_status_() {
  if (this->online_status_ == OnlineStatus::OFFLINE || millis() - this->last_advertisement_ < this->offline_timeout_) {
    return;
  }

  ESP_LOGW(TAG, "No advertisement received for %" PRIu32 " ms, battery offline", this->offline_timeout_);
  this->online_status_ = OnlineStatus::OFFLINE;
  this->publish_device_unavailable_();
}

void LiontronBleAdv::publish_device_unavailable_() {
  this->publish_state_(this->online_status_binary_sensor_, false);
  this->publish_state_(this->errors_text_sensor_, "Offline");
  this->publish_state_(this->firmware_version_text_sensor_, "");
  this->firmware_version_ = {};
  this->publish_pending_ = true;

  this->invalidate_binary_sensor_(this->charging_binary_sensor_);
  this->invalidate_binary_sensor_(this->discharging_binary_sensor_);
  this->invalidate_binary_sensor_(this->pin_changed_binary_sensor_);

  this->publish_state_(this->total_voltage_sensor_, NAN);
  this->publish_state_(this->current_sensor_, NAN);
  this->publish_state_(this->power_sensor_, NAN);
  this->publish_state_(this->charging_power_sensor_, NAN);
  this->publish_state_(this->discharging_power_sensor_, NAN);
  this->publish_state_(this->state_of_charge_sensor_, NAN);
  this->publish_state_(this->capacity_remaining_sensor_, NAN);
  this->publish_state_(this->nominal_capacity_sensor_, NAN);
  this->publish_state_(this->temperature_sensor_, NAN);
  this->publish_state_(this->charging_cycles_sensor_, NAN);
  this->publish_state_(this->errors_bitmask_sensor_, NAN);
  this->publish_state_(this->cell_count_sensor_, NAN);
  this->publish_state_(this->min_cell_voltage_sensor_, NAN);
  this->publish_state_(this->max_cell_voltage_sensor_, NAN);
  this->publish_state_(this->min_voltage_cell_sensor_, NAN);
  this->publish_state_(this->max_voltage_cell_sensor_, NAN);
  this->publish_state_(this->delta_cell_voltage_sensor_, NAN);
  this->publish_state_(this->average_cell_voltage_sensor_, NAN);
  this->publish_state_(this->software_version_sensor_, NAN);

  for (auto &cell : this->cells_) {
    this->publish_state_(cell.cell_voltage_sensor_, NAN);
  }
}

void LiontronBleAdv::dump_config() {
  ESP_LOGCONFIG(TAG, "LiontronBleAdv:");
  ESP_LOGCONFIG(TAG, "  MAC address: %02X:%02X:%02X:%02X:%02X:%02X", (uint8_t) (this->address_ >> 40),
                (uint8_t) (this->address_ >> 32), (uint8_t) (this->address_ >> 24), (uint8_t) (this->address_ >> 16),
                (uint8_t) (this->address_ >> 8), (uint8_t) (this->address_ >> 0));
  ESP_LOGCONFIG(TAG, "  Throttle: %" PRIu32 " ms", this->throttle_);
  ESP_LOGCONFIG(TAG, "  Offline timeout: %" PRIu32 " ms", this->offline_timeout_);

  LOG_BINARY_SENSOR("", "Charging", this->charging_binary_sensor_);
  LOG_BINARY_SENSOR("", "Discharging", this->discharging_binary_sensor_);
  LOG_BINARY_SENSOR("", "PIN changed", this->pin_changed_binary_sensor_);
  LOG_BINARY_SENSOR("", "Online status", this->online_status_binary_sensor_);

  LOG_SENSOR("", "Total voltage", this->total_voltage_sensor_);
  LOG_SENSOR("", "Current", this->current_sensor_);
  LOG_SENSOR("", "Power", this->power_sensor_);
  LOG_SENSOR("", "Charging power", this->charging_power_sensor_);
  LOG_SENSOR("", "Discharging power", this->discharging_power_sensor_);
  LOG_SENSOR("", "State of charge", this->state_of_charge_sensor_);
  LOG_SENSOR("", "Capacity remaining", this->capacity_remaining_sensor_);
  LOG_SENSOR("", "Nominal capacity", this->nominal_capacity_sensor_);
  LOG_SENSOR("", "Temperature", this->temperature_sensor_);
  LOG_SENSOR("", "Charging cycles", this->charging_cycles_sensor_);
  LOG_SENSOR("", "Errors bitmask", this->errors_bitmask_sensor_);
  LOG_SENSOR("", "Cell count", this->cell_count_sensor_);
  LOG_SENSOR("", "Min cell voltage", this->min_cell_voltage_sensor_);
  LOG_SENSOR("", "Max cell voltage", this->max_cell_voltage_sensor_);
  LOG_SENSOR("", "Min voltage cell", this->min_voltage_cell_sensor_);
  LOG_SENSOR("", "Max voltage cell", this->max_voltage_cell_sensor_);
  LOG_SENSOR("", "Delta cell voltage", this->delta_cell_voltage_sensor_);
  LOG_SENSOR("", "Average cell voltage", this->average_cell_voltage_sensor_);
  LOG_SENSOR("", "Software version", this->software_version_sensor_);
  LOG_SENSOR("", "Cell voltage 1", this->cells_[0].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell voltage 2", this->cells_[1].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell voltage 3", this->cells_[2].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell voltage 4", this->cells_[3].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell voltage 5", this->cells_[4].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell voltage 6", this->cells_[5].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell voltage 7", this->cells_[6].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell voltage 8", this->cells_[7].cell_voltage_sensor_);

  LOG_TEXT_SENSOR("", "Errors", this->errors_text_sensor_);
  LOG_TEXT_SENSOR("", "Firmware version", this->firmware_version_text_sensor_);
}

void LiontronBleAdv::publish_state_(binary_sensor::BinarySensor *binary_sensor, const bool &state) {
  if (binary_sensor == nullptr)
    return;

  binary_sensor->publish_state(state);
}

void LiontronBleAdv::invalidate_binary_sensor_(binary_sensor::BinarySensor *binary_sensor) {
  if (binary_sensor == nullptr)
    return;

  binary_sensor->invalidate_state();
}

void LiontronBleAdv::publish_state_(sensor::Sensor *sensor, float value) {
  if (sensor == nullptr)
    return;

  sensor->publish_state(value);
}

void LiontronBleAdv::publish_state_(text_sensor::TextSensor *text_sensor, const std::string &state) {
  if (text_sensor == nullptr)
    return;

  text_sensor->publish_state(state);
}

std::string LiontronBleAdv::bitmask_to_string_(const char *const messages[], const uint8_t &messages_size,
                                               const uint16_t &mask) {
  std::string values;
  if (mask) {
    for (int i = 0; i < messages_size; i++) {
      if (mask & (1 << i)) {
        values.append(messages[i]);
        values.append(";");
      }
    }
    if (!values.empty()) {
      values.pop_back();
    }
  }
  return values;
}

}  // namespace esphome::liontron_ble_adv
