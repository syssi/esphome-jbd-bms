import esphome.codegen as cg
from esphome.components import text_sensor
import esphome.config_validation as cv
from esphome.const import ENTITY_CATEGORY_DIAGNOSTIC

from . import CONF_LIONTRON_BLE_ADV_ID, LIONTRON_BLE_ADV_COMPONENT_SCHEMA

DEPENDENCIES = ["liontron_ble_adv"]

CODEOWNERS = ["@syssi"]

CONF_ERRORS = "errors"
CONF_FIRMWARE_VERSION = "firmware_version"

TEXT_SENSOR_DEFS = {
    CONF_ERRORS: {
        "icon": "mdi:alert-circle-outline",
    },
    CONF_FIRMWARE_VERSION: {
        "icon": "mdi:tag",
        "entity_category": ENTITY_CATEGORY_DIAGNOSTIC,
    },
}

CONFIG_SCHEMA = LIONTRON_BLE_ADV_COMPONENT_SCHEMA.extend(
    {
        cv.Optional(key): text_sensor.text_sensor_schema(**kwargs)
        for key, kwargs in TEXT_SENSOR_DEFS.items()
    }
)


async def to_code(config):
    hub = await cg.get_variable(config[CONF_LIONTRON_BLE_ADV_ID])
    for key in TEXT_SENSOR_DEFS:
        if key in config:
            sens = await text_sensor.new_text_sensor(config[key])
            cg.add(getattr(hub, f"set_{key}_text_sensor")(sens))
