#include <gtest/gtest.h>
#include "common.h"
#include "frames.h"

namespace esphome::liontron_ble_adv::testing {

// ── Voltage, current and power ────────────────────────────────────────────────

TEST(LiontronBleAdvTest, TotalVoltage) {
  TestableLiontronBleAdv bms;
  sensor::Sensor total;
  bms.set_total_voltage_sensor(&total);

  bms.on_manufacturer_data(ADV_FRAME);

  EXPECT_NEAR(total.state, 13.11f, 0.001f);
}

TEST(LiontronBleAdvTest, CurrentAndPower) {
  TestableLiontronBleAdv bms;
  sensor::Sensor current, power, charging_power, discharging_power;
  bms.set_current_sensor(&current);
  bms.set_power_sensor(&power);
  bms.set_charging_power_sensor(&charging_power);
  bms.set_discharging_power_sensor(&discharging_power);

  bms.on_manufacturer_data(ADV_FRAME);

  EXPECT_NEAR(current.state, -0.77f, 0.001f);
  EXPECT_NEAR(power.state, -10.09f, 0.01f);
  EXPECT_NEAR(charging_power.state, 0.0f, 0.001f);
  EXPECT_NEAR(discharging_power.state, 10.09f, 0.01f);
}

TEST(LiontronBleAdvTest, CurrentAndCapacityOfFurtherCaptures) {
  TestableLiontronBleAdv bms;
  sensor::Sensor current, capacity_remaining;
  bms.set_current_sensor(&current);
  bms.set_capacity_remaining_sensor(&capacity_remaining);

  bms.on_manufacturer_data(ADV_FRAME_095A);
  EXPECT_NEAR(current.state, -0.95f, 0.001f);
  EXPECT_NEAR(capacity_remaining.state, 103.56f, 0.001f);

  bms.on_manufacturer_data(ADV_FRAME_060A);
  EXPECT_NEAR(current.state, -0.60f, 0.001f);
  EXPECT_NEAR(capacity_remaining.state, 103.53f, 0.001f);
}

// ── Capacity, state of charge, temperature and cycles ─────────────────────────

TEST(LiontronBleAdvTest, Capacity) {
  TestableLiontronBleAdv bms;
  sensor::Sensor capacity_remaining, nominal_capacity, state_of_charge;
  bms.set_capacity_remaining_sensor(&capacity_remaining);
  bms.set_nominal_capacity_sensor(&nominal_capacity);
  bms.set_state_of_charge_sensor(&state_of_charge);

  bms.on_manufacturer_data(ADV_FRAME);

  EXPECT_NEAR(capacity_remaining.state, 103.57f, 0.001f);
  EXPECT_NEAR(nominal_capacity.state, 161.49f, 0.001f);
  EXPECT_FLOAT_EQ(state_of_charge.state, 64.0f);
}

TEST(LiontronBleAdvTest, TemperatureAndCycles) {
  TestableLiontronBleAdv bms;
  sensor::Sensor temperature, cycles;
  bms.set_temperature_sensor(&temperature);
  bms.set_charging_cycles_sensor(&cycles);

  bms.on_manufacturer_data(ADV_FRAME);

  EXPECT_FLOAT_EQ(temperature.state, 12.0f);
  EXPECT_FLOAT_EQ(cycles.state, 254.0f);
}

TEST(LiontronBleAdvTest, TemperatureBelowZero) {
  TestableLiontronBleAdv bms;
  sensor::Sensor temperature;
  bms.set_temperature_sensor(&temperature);

  bms.on_manufacturer_data(ADV_FRAME_ERRORS_SYNTHETIC);

  EXPECT_FLOAT_EQ(temperature.state, -20.0f);
}

TEST(LiontronBleAdvTest, SoftwareVersion) {
  TestableLiontronBleAdv bms;
  sensor::Sensor software_version;
  bms.set_software_version_sensor(&software_version);

  bms.on_manufacturer_data(ADV_FRAME);

  EXPECT_FLOAT_EQ(software_version.state, 37.0f);
}

// ── Cells ─────────────────────────────────────────────────────────────────────

TEST(LiontronBleAdvTest, CellVoltages4S) {
  TestableLiontronBleAdv bms;
  sensor::Sensor cell_count, cells[MAX_CELLS], min_cell, max_cell, delta, average;
  bms.set_cell_count_sensor(&cell_count);
  for (uint8_t i = 0; i < MAX_CELLS; i++)
    bms.set_cell_voltage_sensor(i, &cells[i]);
  bms.set_min_cell_voltage_sensor(&min_cell);
  bms.set_max_cell_voltage_sensor(&max_cell);
  bms.set_delta_cell_voltage_sensor(&delta);
  bms.set_average_cell_voltage_sensor(&average);

  bms.on_manufacturer_data(ADV_FRAME);

  EXPECT_FLOAT_EQ(cell_count.state, 4.0f);
  for (uint8_t i = 0; i < 4; i++)
    EXPECT_NEAR(cells[i].state, 3.27f, 0.0001f);
  // Cells 5-8 are not published on a 4S pack
  for (uint8_t i = 4; i < MAX_CELLS; i++)
    EXPECT_FALSE(cells[i].has_state());
  EXPECT_NEAR(min_cell.state, 3.27f, 0.0001f);
  EXPECT_NEAR(max_cell.state, 3.27f, 0.0001f);
  EXPECT_NEAR(delta.state, 0.0f, 0.0001f);
  EXPECT_NEAR(average.state, 3.27f, 0.0001f);
}

TEST(LiontronBleAdvTest, CellVoltages8S) {
  TestableLiontronBleAdv bms;
  sensor::Sensor cell_count, cells[MAX_CELLS], min_cell, max_cell, min_voltage_cell, max_voltage_cell, delta, average;
  bms.set_cell_count_sensor(&cell_count);
  for (uint8_t i = 0; i < MAX_CELLS; i++)
    bms.set_cell_voltage_sensor(i, &cells[i]);
  bms.set_min_cell_voltage_sensor(&min_cell);
  bms.set_max_cell_voltage_sensor(&max_cell);
  bms.set_min_voltage_cell_sensor(&min_voltage_cell);
  bms.set_max_voltage_cell_sensor(&max_voltage_cell);
  bms.set_delta_cell_voltage_sensor(&delta);
  bms.set_average_cell_voltage_sensor(&average);

  bms.on_manufacturer_data(ADV_FRAME_8S_SCALED_SYNTHETIC);

  const float expected[MAX_CELLS] = {3.27f, 3.26f, 3.28f, 3.27f, 3.25f, 3.29f, 3.27f, 3.27f};
  EXPECT_FLOAT_EQ(cell_count.state, 8.0f);
  for (uint8_t i = 0; i < MAX_CELLS; i++)
    EXPECT_NEAR(cells[i].state, expected[i], 0.0001f);
  EXPECT_NEAR(min_cell.state, 3.25f, 0.0001f);
  EXPECT_NEAR(max_cell.state, 3.29f, 0.0001f);
  EXPECT_FLOAT_EQ(min_voltage_cell.state, 5.0f);
  EXPECT_FLOAT_EQ(max_voltage_cell.state, 6.0f);
  EXPECT_NEAR(delta.state, 0.04f, 0.0001f);
  EXPECT_NEAR(average.state, 3.27f, 0.0001f);
}

// ── Scale flag (byte 15, bits 0-1) ────────────────────────────────────────────

TEST(LiontronBleAdvTest, ScaleFlagMultipliesCurrentAndCapacity) {
  TestableLiontronBleAdv bms;
  sensor::Sensor total, current, power, capacity_remaining, nominal_capacity, cycles;
  bms.set_total_voltage_sensor(&total);
  bms.set_current_sensor(&current);
  bms.set_power_sensor(&power);
  bms.set_capacity_remaining_sensor(&capacity_remaining);
  bms.set_nominal_capacity_sensor(&nominal_capacity);
  bms.set_charging_cycles_sensor(&cycles);

  bms.on_manufacturer_data(ADV_FRAME_8S_SCALED_SYNTHETIC);

  EXPECT_NEAR(total.state, 26.20f, 0.001f);
  EXPECT_NEAR(current.state, -7.70f, 0.001f);
  EXPECT_NEAR(power.state, -201.74f, 0.01f);
  EXPECT_NEAR(capacity_remaining.state, 1035.70f, 0.01f);
  EXPECT_NEAR(nominal_capacity.state, 1614.90f, 0.01f);
  // The scale bits are part of byte 15 but do not change the cycles
  EXPECT_FLOAT_EQ(cycles.state, 254.0f);
}

// ── Status: errors, PIN and MOSFETs ───────────────────────────────────────────

TEST(LiontronBleAdvTest, NoErrors) {
  TestableLiontronBleAdv bms;
  sensor::Sensor errors_bitmask;
  text_sensor::TextSensor errors;
  bms.set_errors_bitmask_sensor(&errors_bitmask);
  bms.set_errors_text_sensor(&errors);

  bms.on_manufacturer_data(ADV_FRAME);

  // The PIN changed flag (bit 14) is not an error
  EXPECT_FLOAT_EQ(errors_bitmask.state, 0.0f);
  EXPECT_EQ(errors.state, "");
}

TEST(LiontronBleAdvTest, Errors) {
  TestableLiontronBleAdv bms;
  sensor::Sensor errors_bitmask;
  text_sensor::TextSensor errors;
  bms.set_errors_bitmask_sensor(&errors_bitmask);
  bms.set_errors_text_sensor(&errors);

  bms.on_manufacturer_data(ADV_FRAME_ERRORS_SYNTHETIC);

  EXPECT_FLOAT_EQ(errors_bitmask.state, 4353.0f);
  EXPECT_EQ(errors.state, "Cell overvoltage;Charging overcurrent;Mosfet Software Lock");
}

TEST(LiontronBleAdvTest, MosfetStatus) {
  TestableLiontronBleAdv bms;
  binary_sensor::BinarySensor charging, discharging;
  bms.set_charging_binary_sensor(&charging);
  bms.set_discharging_binary_sensor(&discharging);

  bms.on_manufacturer_data(ADV_FRAME);
  EXPECT_TRUE(charging.state);
  EXPECT_TRUE(discharging.state);

  bms.on_manufacturer_data(ADV_FRAME_ERRORS_SYNTHETIC);
  EXPECT_FALSE(charging.state);
  EXPECT_FALSE(discharging.state);
}

TEST(LiontronBleAdvTest, PinChanged) {
  TestableLiontronBleAdv bms;
  binary_sensor::BinarySensor pin_changed;
  bms.set_pin_changed_binary_sensor(&pin_changed);

  // A set flag is certain without the firmware version
  bms.on_manufacturer_data(ADV_FRAME);
  EXPECT_TRUE(pin_changed.state);
}

TEST(LiontronBleAdvTest, PinChangedBecomesUnknownIfClearedWithoutFirmwareVersion) {
  TestableLiontronBleAdv bms;
  binary_sensor::BinarySensor pin_changed;
  bms.set_pin_changed_binary_sensor(&pin_changed);

  bms.on_manufacturer_data(ADV_FRAME);
  ASSERT_TRUE(pin_changed.state);

  // The flag was cleared, but without the firmware variant the state is unknown
  bms.on_manufacturer_data(ADV_FRAME_8S_SCALED_SYNTHETIC);

  EXPECT_FALSE(pin_changed.has_state());
}

TEST(LiontronBleAdvTest, PinNotChangedOnceFirmwareIsKnown) {
  TestableLiontronBleAdv bms;
  binary_sensor::BinarySensor pin_changed;
  bms.set_pin_changed_binary_sensor(&pin_changed);

  bms.on_service_data(SERVICE_DATA_FRAME);
  bms.on_manufacturer_data(ADV_FRAME_8S_SCALED_SYNTHETIC);

  ASSERT_TRUE(pin_changed.has_state());
  EXPECT_FALSE(pin_changed.state);
}

TEST(LiontronBleAdvTest, PinUnknownWithoutFirmwareVersion) {
  TestableLiontronBleAdv bms;
  binary_sensor::BinarySensor pin_changed;
  bms.set_pin_changed_binary_sensor(&pin_changed);

  // A cleared flag depends on the firmware variant, which is unknown yet
  bms.on_manufacturer_data(ADV_FRAME_8S_SCALED_SYNTHETIC);

  EXPECT_FALSE(pin_changed.has_state());
}

TEST(LiontronBleAdvTest, PinAlwaysChangedOnFirmwareG) {
  TestableLiontronBleAdv bms;
  binary_sensor::BinarySensor pin_changed;
  bms.set_pin_changed_binary_sensor(&pin_changed);

  bms.on_service_data({'G', 0x00, 0x01});
  bms.on_manufacturer_data(ADV_FRAME_8S_SCALED_SYNTHETIC);

  EXPECT_TRUE(pin_changed.state);
}

TEST(LiontronBleAdvTest, ShortFrameIsIgnored) {
  TestableLiontronBleAdv bms;
  sensor::Sensor total;
  bms.set_total_voltage_sensor(&total);

  std::vector<uint8_t> short_frame(ADV_FRAME.begin(), ADV_FRAME.end() - 1);
  bms.on_manufacturer_data(short_frame);

  EXPECT_FALSE(total.has_state());
}

// ── Firmware version (service data) ───────────────────────────────────────────

TEST(LiontronBleAdvTest, FirmwareVersion) {
  TestableLiontronBleAdv bms;
  text_sensor::TextSensor firmware_version;
  bms.set_firmware_version_text_sensor(&firmware_version);

  bms.on_service_data(SERVICE_DATA_FRAME);

  EXPECT_EQ(firmware_version.state, "F000.062");
}

TEST(LiontronBleAdvTest, ShortServiceDataIsIgnored) {
  TestableLiontronBleAdv bms;
  text_sensor::TextSensor firmware_version;
  bms.set_firmware_version_text_sensor(&firmware_version);

  bms.on_service_data({0x46, 0x00});

  EXPECT_FALSE(firmware_version.has_state());
}

// ── Throttle ──────────────────────────────────────────────────────────────────

TEST(LiontronBleAdvTest, ThrottleDropsFramesWithinThePeriod) {
  TestableLiontronBleAdv bms;
  sensor::Sensor current;
  bms.set_current_sensor(&current);
  bms.set_throttle(60000);

  bms.on_manufacturer_data(ADV_FRAME);
  bms.on_manufacturer_data(ADV_FRAME_095A);

  EXPECT_NEAR(current.state, -0.77f, 0.001f);
}

TEST(LiontronBleAdvTest, ThrottleZeroPublishesEveryFrame) {
  TestableLiontronBleAdv bms;
  sensor::Sensor current;
  bms.set_current_sensor(&current);
  bms.set_throttle(0);

  bms.on_manufacturer_data(ADV_FRAME);
  bms.on_manufacturer_data(ADV_FRAME_095A);

  EXPECT_NEAR(current.state, -0.95f, 0.001f);
}

TEST(LiontronBleAdvTest, FirstFrameAfterOfflineIgnoresThrottle) {
  TestableLiontronBleAdv bms;
  sensor::Sensor current;
  bms.set_current_sensor(&current);
  bms.set_throttle(60000);
  bms.set_offline_timeout(0);

  bms.on_manufacturer_data(ADV_FRAME);
  bms.check_online_status_();
  ASSERT_TRUE(std::isnan(current.state));

  // Within the throttle period, but the sensors must not stay NAN until it ends
  bms.on_manufacturer_data(ADV_FRAME_095A);

  EXPECT_NEAR(current.state, -0.95f, 0.001f);
}

TEST(LiontronBleAdvTest, ThrottledFrameKeepsTheBatteryOnline) {
  TestableLiontronBleAdv bms;
  binary_sensor::BinarySensor online;
  bms.set_online_status_binary_sensor(&online);
  bms.set_throttle(60000);
  bms.set_offline_timeout(60000);

  bms.on_manufacturer_data(ADV_FRAME);
  bms.on_manufacturer_data(ADV_FRAME_095A);
  bms.check_online_status_();

  EXPECT_TRUE(online.state);
}

TEST(LiontronBleAdvTest, FirmwareVersionPublishedOnlyOnChange) {
  TestableLiontronBleAdv bms;
  text_sensor::TextSensor firmware_version;
  bms.set_firmware_version_text_sensor(&firmware_version);
  int publish_count = 0;
  firmware_version.add_on_state_callback([&](auto &&...) { publish_count++; });

  bms.on_service_data(SERVICE_DATA_FRAME);
  bms.on_service_data(SERVICE_DATA_FRAME);
  EXPECT_EQ(publish_count, 1);

  bms.on_service_data({'G', 0x00, 0x01});
  EXPECT_EQ(publish_count, 2);
  EXPECT_EQ(firmware_version.state, "G000.001");
}

// ── Online status and timeout ─────────────────────────────────────────────────

TEST(LiontronBleAdvTest, OnlineOnFirstAdvertisement) {
  TestableLiontronBleAdv bms;
  binary_sensor::BinarySensor online;
  bms.set_online_status_binary_sensor(&online);

  bms.on_manufacturer_data(ADV_FRAME);

  EXPECT_TRUE(online.state);
}

TEST(LiontronBleAdvTest, InvalidFrameDoesNotSetOnline) {
  TestableLiontronBleAdv bms;
  binary_sensor::BinarySensor online;
  bms.set_online_status_binary_sensor(&online);

  bms.on_manufacturer_data({0x00, 0x00});

  EXPECT_FALSE(online.has_state());
}

TEST(LiontronBleAdvTest, StaysOnlineWithinTimeout) {
  TestableLiontronBleAdv bms;
  sensor::Sensor total;
  binary_sensor::BinarySensor online;
  bms.set_total_voltage_sensor(&total);
  bms.set_online_status_binary_sensor(&online);
  bms.set_offline_timeout(60000);

  bms.on_manufacturer_data(ADV_FRAME);
  bms.check_online_status_();

  EXPECT_TRUE(online.state);
  EXPECT_NEAR(total.state, 13.11f, 0.001f);
}

TEST(LiontronBleAdvTest, OfflineAfterTimeout) {
  TestableLiontronBleAdv bms;
  sensor::Sensor total;
  binary_sensor::BinarySensor online, charging;
  text_sensor::TextSensor errors;
  bms.set_total_voltage_sensor(&total);
  bms.set_online_status_binary_sensor(&online);
  bms.set_charging_binary_sensor(&charging);
  bms.set_errors_text_sensor(&errors);
  bms.set_offline_timeout(0);

  bms.on_manufacturer_data(ADV_FRAME);
  ASSERT_TRUE(online.state);
  bms.check_online_status_();

  EXPECT_FALSE(online.state);
  EXPECT_TRUE(std::isnan(total.state));
  EXPECT_FALSE(charging.has_state());
  EXPECT_EQ(errors.state, "Offline");
}

TEST(LiontronBleAdvTest, OfflineIfNeverSeen) {
  TestableLiontronBleAdv bms;
  binary_sensor::BinarySensor online;
  bms.set_online_status_binary_sensor(&online);
  bms.set_offline_timeout(0);

  bms.check_online_status_();

  ASSERT_TRUE(online.has_state());
  EXPECT_FALSE(online.state);
}

TEST(LiontronBleAdvTest, OfflineResetsFirmwareVersion) {
  TestableLiontronBleAdv bms;
  binary_sensor::BinarySensor pin_changed;
  text_sensor::TextSensor firmware_version;
  bms.set_pin_changed_binary_sensor(&pin_changed);
  bms.set_firmware_version_text_sensor(&firmware_version);

  bms.on_service_data({'G', 0x00, 0x01});
  bms.publish_device_unavailable_();
  EXPECT_EQ(firmware_version.state, "");

  // The firmware letter of the previous battery no longer forces the PIN changed flag
  bms.on_manufacturer_data(ADV_FRAME_8S_SCALED_SYNTHETIC);
  EXPECT_FALSE(pin_changed.has_state());
}

TEST(LiontronBleAdvTest, OnlineAgainAfterNextAdvertisement) {
  TestableLiontronBleAdv bms;
  sensor::Sensor total;
  binary_sensor::BinarySensor online;
  bms.set_total_voltage_sensor(&total);
  bms.set_online_status_binary_sensor(&online);
  bms.set_offline_timeout(0);

  bms.on_manufacturer_data(ADV_FRAME);
  bms.check_online_status_();
  EXPECT_FALSE(online.state);

  bms.on_manufacturer_data(ADV_FRAME_095A);

  EXPECT_TRUE(online.state);
  EXPECT_NEAR(total.state, 13.11f, 0.001f);
}

}  // namespace esphome::liontron_ble_adv::testing
