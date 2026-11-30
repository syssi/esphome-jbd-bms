#pragma once
#include <cstdint>
#include <vector>

namespace esphome::liontron_ble_adv::testing {

// Source: issue #288, LIONTRON 12.8 V 150 Ah, name "08201501111", firmware "F000.062".
// Manufacturer data (company ID 0x0211) without the company ID. Decoded key values:
//   total_voltage: 13.11 V          current: -0.77 A        power: -10.09 W
//   capacity_remaining: 103.57 Ah   nominal_capacity: 161.49 Ah
//   state_of_charge: 64 %           temperature: 12 °C      charging_cycles: 254
//   cell_count: 4                   cell_voltage[0..3]: 3.27 V
//   errors_bitmask: 0               pin_changed: true       charging/discharging: true
//   software_version: 37
static const std::vector<uint8_t> ADV_FRAME = {
    0x00, 0x00, 0x40, 0x00, 0x28, 0xFB, 0x7F, 0xB2, 0x28, 0x75, 0x3F, 0x15, 0x80, 0xAB,
    0x03, 0xF8, 0x00, 0xB1, 0xB1, 0xB1, 0xB1, 0x00, 0x00, 0x00, 0x00, 0x25, 0x80,
};

//   current: -0.95 A    capacity_remaining: 103.56 Ah
static const std::vector<uint8_t> ADV_FRAME_095A = {
    0x00, 0x00, 0x40, 0x00, 0x28, 0xFB, 0x7F, 0xA0, 0x28, 0x74, 0x3F, 0x15, 0x80, 0xAB,
    0x03, 0xF8, 0x00, 0xB1, 0xB1, 0xB1, 0xB1, 0x00, 0x00, 0x00, 0x00, 0x25, 0x80,
};

//   current: -0.60 A    capacity_remaining: 103.53 Ah
static const std::vector<uint8_t> ADV_FRAME_060A = {
    0x00, 0x00, 0x40, 0x00, 0x28, 0xFB, 0x7F, 0xC3, 0x28, 0x71, 0x3F, 0x15, 0x80, 0xAB,
    0x03, 0xF8, 0x00, 0xB1, 0xB1, 0xB1, 0xB1, 0x00, 0x00, 0x00, 0x00, 0x25, 0x80,
};

//   firmware_version: "F000.062"
static const std::vector<uint8_t> SERVICE_DATA_FRAME = {0x46, 0x00, 0x3E};

// SYNTHETIC FRAME - NOT A REAL HARDWARE CAPTURE.
// ADV_FRAME with errors, both MOSFETs off and a temperature below zero. Decoded values:
//   status: 0x5101 -> errors_bitmask: 0x1101 (4353), pin_changed: true
//   errors: "Cell overvoltage;Charging overcurrent;Mosfet Software Lock"
//   charging/discharging: false     temperature: -20 °C     total_voltage: 13.11 V
static const std::vector<uint8_t> ADV_FRAME_ERRORS_SYNTHETIC = {
    0x00, 0x00, 0x51, 0x01, 0x28, 0xF8, 0x7F, 0xB2, 0x28, 0x75, 0x3F, 0x15, 0x80, 0x2B,
    0x03, 0xF8, 0x00, 0xB1, 0xB1, 0xB1, 0xB1, 0x00, 0x00, 0x00, 0x00, 0x25, 0x80,
};

// SYNTHETIC FRAME - NOT A REAL HARDWARE CAPTURE.
// 8S pack in 100 mA / 100 mAh units (byte 15, bits 0-1 == 0x03), PIN not changed. Decoded values:
//   total_voltage: 26.20 V          current: -7.70 A        power: -201.74 W
//   capacity_remaining: 1035.70 Ah  nominal_capacity: 1614.90 Ah
//   cell_count: 8                   charging_cycles: 254    pin_changed: false
//   cell_voltage: 3.27 3.26 3.28 3.27 3.25 3.29 3.27 3.27 V
//   min: 3.25 V (cell 5)  max: 3.29 V (cell 6)  delta: 0.04 V  average: 3.27 V
static const std::vector<uint8_t> ADV_FRAME_8S_SCALED_SYNTHETIC = {
    0x00, 0x00, 0x00, 0x00, 0x51, 0xE3, 0x7F, 0xB2, 0x28, 0x75, 0x3F, 0x15, 0x80, 0xAF,
    0x03, 0xFB, 0x00, 0xB1, 0xB0, 0xB2, 0xB1, 0xAF, 0xB3, 0xB1, 0xB1, 0x25, 0x80,
};

}  // namespace esphome::liontron_ble_adv::testing
