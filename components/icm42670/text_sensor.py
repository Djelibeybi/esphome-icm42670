import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import text_sensor
from esphome.const import (
    CONF_ID,
)
from . import icm42670_ns, ICM42670Component

CONF_ICM42670_ID = "icm42670_id"
CONF_ORIENTATION = "orientation"

ICM42670OrientationTextSensor = icm42670_ns.class_(
    "ICM42670OrientationTextSensor", text_sensor.TextSensor, cg.Component
)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_ICM42670_ID): cv.use_id(ICM42670Component),
        cv.Optional(CONF_ORIENTATION): text_sensor.text_sensor_schema(
            ICM42670OrientationTextSensor,
            icon="mdi:screen-rotation",
        ),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_ICM42670_ID])

    if CONF_ORIENTATION in config:
        sens = await text_sensor.new_text_sensor(config[CONF_ORIENTATION])
        await cg.register_component(sens, config[CONF_ORIENTATION])
        cg.add(sens.set_parent(parent))
