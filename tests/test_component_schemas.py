"""Schema structure tests for jbd_bms ESPHome component modules."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).parent.parent))

import components.jbd_bms as hub  # noqa: E402
from components.jbd_bms import binary_sensor, button, sensor, switch, text_sensor  # noqa: E402
import components.jbd_bms_ble as hub_ble  # noqa: E402
from components.jbd_bms_ble import (  # noqa: E402
    binary_sensor as ble_binary_sensor,  # noqa: E402
    button as ble_button,  # noqa: E402
    sensor as ble_sensor,
    switch as ble_switch,  # noqa: E402
    text_sensor as ble_text_sensor,
)
from components.jbd_bms_up_pack import (  # noqa: E402
    binary_sensor as up_pack_binary_sensor,
    sensor as up_pack_sensor,
    text_sensor as up_pack_text_sensor,
)
import components.liontron_ble_adv as hub_liontron  # noqa: E402
from components.liontron_ble_adv import (  # noqa: E402
    binary_sensor as liontron_binary_sensor,
    sensor as liontron_sensor,
    text_sensor as liontron_text_sensor,
)


class TestHubConstants:
    def test_conf_ids_defined(self):
        assert hub.CONF_JBD_BMS_ID == "jbd_bms_id"
        assert hub_ble.CONF_JBD_BMS_BLE_ID == "jbd_bms_ble_id"

    def test_auto_retrieve_hardware_version_defined(self):
        assert (
            hub.CONF_AUTO_RETRIEVE_HARDWARE_VERSION == "auto_retrieve_hardware_version"
        )
        assert (
            hub_ble.CONF_AUTO_RETRIEVE_HARDWARE_VERSION
            == "auto_retrieve_hardware_version"
        )


class TestSensorLists:
    def test_cells_count(self):
        assert len(sensor.CELLS) == 32
        assert len(ble_sensor.CELLS) == 32

    def test_cells_naming(self):
        assert sensor.CELLS[0] == "cell_voltage_1"
        assert sensor.CELLS[31] == "cell_voltage_32"
        for i, key in enumerate(sensor.CELLS, 1):
            assert key == f"cell_voltage_{i}"

    def test_temperatures_count(self):
        assert len(sensor.TEMPERATURES) == 6
        assert len(ble_sensor.TEMPERATURES) == 6

    def test_temperatures_naming(self):
        assert sensor.TEMPERATURES[0] == "temperature_1"
        assert sensor.TEMPERATURES[5] == "temperature_6"
        for i, key in enumerate(sensor.TEMPERATURES, 1):
            assert key == f"temperature_{i}"

    def test_sensor_defs_completeness(self):
        assert "total_voltage" in sensor.SENSOR_DEFS
        assert "state_of_charge" in sensor.SENSOR_DEFS
        assert sensor.CONF_MIN_CELL_VOLTAGE in sensor.SENSOR_DEFS
        assert sensor.CONF_MAX_CELL_VOLTAGE in sensor.SENSOR_DEFS
        assert sensor.CONF_DELTA_CELL_VOLTAGE in sensor.SENSOR_DEFS
        assert len(sensor.SENSOR_DEFS) == 32

    def test_no_cell_keys_in_sensor_defs(self):
        for key in sensor.SENSOR_DEFS:
            assert key not in sensor.CELLS
            assert key not in sensor.TEMPERATURES


PROTECTION_KEYS = [
    "cell_overvoltage_protection",
    "cell_undervoltage_protection",
    "pack_overvoltage_protection",
    "pack_undervoltage_protection",
    "charge_overtemperature_protection",
    "charge_undertemperature_protection",
    "discharge_overtemperature_protection",
    "discharge_undertemperature_protection",
    "charge_overcurrent_protection",
    "discharge_overcurrent_protection",
    "short_circuit_protection",
    "ic_frontend_error",
    "mosfet_software_lock",
]


class TestBinarySensorConstants:
    def test_binary_sensor_defs_dict(self):
        from components.jbd_bms.const import CONF_CHARGING, CONF_DISCHARGING

        assert CONF_CHARGING in binary_sensor.BINARY_SENSOR_DEFS
        assert CONF_DISCHARGING in binary_sensor.BINARY_SENSOR_DEFS
        assert binary_sensor.CONF_BALANCING in binary_sensor.BINARY_SENSOR_DEFS
        assert binary_sensor.CONF_ONLINE_STATUS in binary_sensor.BINARY_SENSOR_DEFS
        assert binary_sensor.CONF_HEATING in binary_sensor.BINARY_SENSOR_DEFS
        assert len(binary_sensor.BINARY_SENSOR_DEFS) == 18

    def test_protection_sensors_in_defs(self):
        for key in PROTECTION_KEYS:
            assert key in binary_sensor.BINARY_SENSOR_DEFS, (
                f"{key} missing from jbd_bms BINARY_SENSOR_DEFS"
            )

    def test_ble_binary_sensor_defs_dict(self):
        from components.jbd_bms_ble.const import CONF_CHARGING, CONF_DISCHARGING

        assert CONF_CHARGING in ble_binary_sensor.BINARY_SENSOR_DEFS
        assert CONF_DISCHARGING in ble_binary_sensor.BINARY_SENSOR_DEFS
        assert ble_binary_sensor.CONF_BALANCING in ble_binary_sensor.BINARY_SENSOR_DEFS
        assert (
            ble_binary_sensor.CONF_ONLINE_STATUS in ble_binary_sensor.BINARY_SENSOR_DEFS
        )
        assert ble_binary_sensor.CONF_HEATING in ble_binary_sensor.BINARY_SENSOR_DEFS
        assert len(ble_binary_sensor.BINARY_SENSOR_DEFS) == 18

    def test_ble_protection_sensors_in_defs(self):
        for key in PROTECTION_KEYS:
            assert key in ble_binary_sensor.BINARY_SENSOR_DEFS, (
                f"{key} missing from jbd_bms_ble BINARY_SENSOR_DEFS"
            )


class TestTextSensorConstants:
    def test_text_sensors_list(self):
        assert text_sensor.CONF_ERRORS in text_sensor.TEXT_SENSORS
        assert text_sensor.CONF_OPERATION_STATUS in text_sensor.TEXT_SENSORS
        assert text_sensor.CONF_DEVICE_MODEL in text_sensor.TEXT_SENSORS
        assert text_sensor.CONF_BALANCING_CELLS in text_sensor.TEXT_SENSORS
        assert len(text_sensor.TEXT_SENSORS) == 4

    def test_ble_text_sensors_list(self):
        assert ble_text_sensor.CONF_ERRORS in ble_text_sensor.TEXT_SENSORS
        assert ble_text_sensor.CONF_BALANCING_CELLS in ble_text_sensor.TEXT_SENSORS
        assert len(ble_text_sensor.TEXT_SENSORS) == 4


class TestSwitchConstants:
    def test_switches_dict(self):
        from components.jbd_bms.const import CONF_CHARGING, CONF_DISCHARGING

        assert CONF_DISCHARGING in switch.SWITCHES
        assert CONF_CHARGING in switch.SWITCHES
        assert switch.CONF_BALANCER in switch.SWITCHES
        assert len(switch.SWITCHES) == 3

    def test_ble_switches_dict(self):
        from components.jbd_bms_ble.const import CONF_CHARGING, CONF_DISCHARGING

        assert CONF_DISCHARGING in ble_switch.SWITCHES
        assert CONF_CHARGING in ble_switch.SWITCHES
        assert ble_switch.CONF_BALANCER in ble_switch.SWITCHES
        assert len(ble_switch.SWITCHES) == 3


class TestButtonConstants:
    def test_buttons_dict(self):
        assert button.CONF_RETRIEVE_HARDWARE_VERSION in button.BUTTONS
        assert button.CONF_RETRIEVE_ERROR_COUNTS in button.BUTTONS
        assert button.CONF_FORCE_SOC_RESET in button.BUTTONS
        assert button.CONF_AUTOMATIC_BALANCING in button.BUTTONS
        assert button.CONF_CLEAR_ALARM in button.BUTTONS
        assert len(button.BUTTONS) == 5

    def test_button_payloads(self):
        assert button.BUTTONS[button.CONF_FORCE_SOC_RESET] == (
            button.JBD_CMD_WRITE,
            0x0A,
            [0x01, 0x00],
        )
        assert button.BUTTONS[button.CONF_AUTOMATIC_BALANCING] == (
            button.JBD_CMD_WRITE,
            0x0A,
            [0x07, 0x00],
        )
        assert button.BUTTONS[button.CONF_CLEAR_ALARM] == (
            button.JBD_CMD_WRITE,
            0x0A,
            [0x04, 0x00],
        )
        assert button.BUTTONS[button.CONF_RETRIEVE_HARDWARE_VERSION] == (
            button.JBD_CMD_READ,
            0x05,
            [],
        )

    def test_ble_buttons_dict(self):
        assert ble_button.CONF_RETRIEVE_HARDWARE_VERSION in ble_button.BUTTONS
        assert ble_button.CONF_AUTOMATIC_BALANCING in ble_button.BUTTONS
        assert ble_button.CONF_CLEAR_ALARM in ble_button.BUTTONS
        assert len(ble_button.BUTTONS) == 5

    def test_ble_button_payloads(self):
        assert ble_button.BUTTONS[ble_button.CONF_FORCE_SOC_RESET] == (
            ble_button.JBD_CMD_WRITE,
            0x0A,
            [0x01, 0x00],
        )
        assert ble_button.BUTTONS[ble_button.CONF_AUTOMATIC_BALANCING] == (
            ble_button.JBD_CMD_WRITE,
            0x0A,
            [0x07, 0x00],
        )
        assert ble_button.BUTTONS[ble_button.CONF_CLEAR_ALARM] == (
            ble_button.JBD_CMD_WRITE,
            0x0A,
            [0x04, 0x00],
        )
        assert ble_button.BUTTONS[ble_button.CONF_RETRIEVE_HARDWARE_VERSION] == (
            ble_button.JBD_CMD_READ,
            0x05,
            [],
        )


class TestJbdBmsUpPackSensorLists:
    def test_cells_count(self):
        assert len(up_pack_sensor.CELLS) == 32

    def test_temperatures_count(self):
        assert len(up_pack_sensor.TEMPERATURES) == 6

    def test_sensor_defs_count(self):
        assert len(up_pack_sensor.SENSOR_DEFS) == 31

    def test_sensor_defs_original_keys(self):
        for key in [
            "total_voltage",
            "current",
            "power",
            "charging_power",
            "discharging_power",
            "state_of_charge",
            "capacity_remaining",
            "nominal_capacity",
            "mosfet_temperature",
            "ambient_temperature",
            "state_of_health",
            "operation_status_bitmask",
            "errors_bitmask",
            "protect_bitmask",
            "charging_cycles",
            "min_cell_voltage",
            "max_cell_voltage",
            "min_voltage_cell",
            "max_voltage_cell",
            "delta_cell_voltage",
            "average_cell_voltage",
            "cell_count",
        ]:
            assert key in up_pack_sensor.SENSOR_DEFS, f"{key} missing from SENSOR_DEFS"

    def test_sensor_defs_new_keys(self):
        assert up_pack_sensor.CONF_RATED_CAPACITY in up_pack_sensor.SENSOR_DEFS
        assert "max_temperature" in up_pack_sensor.SENSOR_DEFS
        assert "min_temperature" in up_pack_sensor.SENSOR_DEFS
        assert up_pack_sensor.CONF_AVERAGE_TEMPERATURE in up_pack_sensor.SENSOR_DEFS
        assert up_pack_sensor.CONF_CHARGE_VOLTAGE_LIMIT in up_pack_sensor.SENSOR_DEFS
        assert up_pack_sensor.CONF_CHARGE_CURRENT_LIMIT in up_pack_sensor.SENSOR_DEFS
        assert up_pack_sensor.CONF_DISCHARGE_VOLTAGE_LIMIT in up_pack_sensor.SENSOR_DEFS
        assert up_pack_sensor.CONF_DISCHARGE_CURRENT_LIMIT in up_pack_sensor.SENSOR_DEFS
        assert up_pack_sensor.CONF_BALANCING_BITMASK in up_pack_sensor.SENSOR_DEFS

    def test_no_cell_or_temperature_keys_in_sensor_defs(self):
        for key in up_pack_sensor.SENSOR_DEFS:
            assert key not in up_pack_sensor.CELLS
            assert key not in up_pack_sensor.TEMPERATURES


class TestJbdBmsUpPackBinarySensorDefs:
    def test_binary_sensor_defs_count(self):
        assert len(up_pack_binary_sensor.BINARY_SENSOR_DEFS) == 7

    def test_binary_sensor_defs_keys(self):
        for key in [
            up_pack_binary_sensor.CONF_BALANCING,
            up_pack_binary_sensor.CONF_CHARGING,
            up_pack_binary_sensor.CONF_DISCHARGING,
            up_pack_binary_sensor.CONF_PRECHARGING,
            up_pack_binary_sensor.CONF_HEAT,
            up_pack_binary_sensor.CONF_FAN,
            up_pack_binary_sensor.CONF_ONLINE_STATUS,
        ]:
            assert key in up_pack_binary_sensor.BINARY_SENSOR_DEFS


class TestJbdBmsUpPackTextSensorDefs:
    def test_text_sensor_defs_count(self):
        assert len(up_pack_text_sensor.TEXT_SENSOR_DEFS) == 5

    def test_text_sensor_defs_keys(self):
        for key in [
            up_pack_text_sensor.CONF_FIRMWARE_VERSION,
            up_pack_text_sensor.CONF_OPERATION_STATUS,
            up_pack_text_sensor.CONF_ERRORS,
            up_pack_text_sensor.CONF_PROTECT,
            up_pack_text_sensor.CONF_DEVICE_MODEL,
        ]:
            assert key in up_pack_text_sensor.TEXT_SENSOR_DEFS


class TestLiontronBleAdvConstants:
    def test_conf_id_defined(self):
        assert hub_liontron.CONF_LIONTRON_BLE_ADV_ID == "liontron_ble_adv_id"

    def test_cells_count(self):
        assert len(liontron_sensor.CELLS) == 8
        assert liontron_sensor.CELLS[0] == "cell_voltage_1"
        assert liontron_sensor.CELLS[7] == "cell_voltage_8"

    def test_sensor_defs(self):
        for key in [
            "total_voltage",
            "current",
            "power",
            "charging_power",
            "discharging_power",
            "state_of_charge",
            "capacity_remaining",
            "nominal_capacity",
            "temperature",
            "charging_cycles",
            "errors_bitmask",
            "cell_count",
            "min_cell_voltage",
            "max_cell_voltage",
            "min_voltage_cell",
            "max_voltage_cell",
            "delta_cell_voltage",
            "average_cell_voltage",
            "software_version",
        ]:
            assert key in liontron_sensor.SENSOR_DEFS, f"{key} missing from SENSOR_DEFS"
        assert len(liontron_sensor.SENSOR_DEFS) == 19

    def test_no_cell_keys_in_sensor_defs(self):
        for key in liontron_sensor.SENSOR_DEFS:
            assert key not in liontron_sensor.CELLS

    def test_binary_sensor_defs(self):
        for key in [
            liontron_binary_sensor.CONF_CHARGING,
            liontron_binary_sensor.CONF_DISCHARGING,
            liontron_binary_sensor.CONF_PIN_CHANGED,
            liontron_binary_sensor.CONF_ONLINE_STATUS,
        ]:
            assert key in liontron_binary_sensor.BINARY_SENSOR_DEFS
        assert len(liontron_binary_sensor.BINARY_SENSOR_DEFS) == 4

    def test_text_sensor_defs(self):
        assert liontron_text_sensor.CONF_ERRORS in liontron_text_sensor.TEXT_SENSOR_DEFS
        assert (
            liontron_text_sensor.CONF_FIRMWARE_VERSION
            in liontron_text_sensor.TEXT_SENSOR_DEFS
        )
        assert len(liontron_text_sensor.TEXT_SENSOR_DEFS) == 2
