import esphome.codegen as cg
from esphome.components import esp32_ble_tracker
import esphome.config_validation as cv
from esphome.const import CONF_ID, CONF_MAC_ADDRESS, CONF_THROTTLE, CONF_TIMEOUT

CODEOWNERS = ["@syssi"]
DOMAIN = "liontron_ble_adv"
DEPENDENCIES = ["esp32_ble_tracker"]
AUTO_LOAD = ["binary_sensor", "sensor", "text_sensor"]
MULTI_CONF = True

CONF_LIONTRON_BLE_ADV_ID = "liontron_ble_adv_id"

liontron_ble_adv_ns = cg.esphome_ns.namespace("liontron_ble_adv")
LiontronBleAdv = liontron_ble_adv_ns.class_(
    "LiontronBleAdv", esp32_ble_tracker.ESPBTDeviceListener, cg.Component
)

LIONTRON_BLE_ADV_COMPONENT_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_LIONTRON_BLE_ADV_ID): cv.use_id(LiontronBleAdv),
    }
)

CONFIG_SCHEMA = cv.All(
    cv.require_esphome_version(2026, 6, 0),
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(LiontronBleAdv),
            cv.Required(CONF_MAC_ADDRESS): cv.mac_address,
            # Publishes at most one advertisement per throttle period
            cv.Optional(
                CONF_THROTTLE, default="5s"
            ): cv.positive_time_period_milliseconds,
            # Reports the battery offline if no advertisement was received for this time
            cv.Optional(
                CONF_TIMEOUT, default="60s"
            ): cv.positive_time_period_milliseconds,
        }
    )
    .extend(esp32_ble_tracker.ESP_BLE_DEVICE_SCHEMA)
    .extend(cv.COMPONENT_SCHEMA),
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await esp32_ble_tracker.register_ble_device(var, config)
    cg.add(var.set_address(config[CONF_MAC_ADDRESS].as_hex))
    cg.add(var.set_throttle(config[CONF_THROTTLE]))
    cg.add(var.set_offline_timeout(config[CONF_TIMEOUT]))
