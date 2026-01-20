import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import automation
from esphome.components import i2c
from esphome.const import CONF_ID, CONF_TRIGGER_ID, CONF_THRESHOLD

CODEOWNERS = ["@Djelibeybi"]
DEPENDENCIES = ["i2c"]
MULTI_CONF = True

CONF_ICM42670_ID = "icm42670_id"

icm42670_ns = cg.esphome_ns.namespace("icm42670")
ICM42670Component = icm42670_ns.class_(
    "ICM42670Component", cg.PollingComponent, i2c.I2CDevice
)

# Enums need to be defined here so they can be shared across platforms
AccelScale = icm42670_ns.enum("AccelScale")
GyroScale = icm42670_ns.enum("GyroScale")
AccelODR = icm42670_ns.enum("AccelODR")
GyroODR = icm42670_ns.enum("GyroODR")
AccelPowerMode = icm42670_ns.enum("AccelPowerMode")
GyroPowerMode = icm42670_ns.enum("GyroPowerMode")

ACCEL_RANGE = {
    "2G": AccelScale.ACCEL_SCALE_2G,
    "4G": AccelScale.ACCEL_SCALE_4G,
    "8G": AccelScale.ACCEL_SCALE_8G,
    "16G": AccelScale.ACCEL_SCALE_16G,
}

GYRO_RANGE = {
    "250DPS": GyroScale.GYRO_SCALE_250DPS,
    "500DPS": GyroScale.GYRO_SCALE_500DPS,
    "1000DPS": GyroScale.GYRO_SCALE_1000DPS,
    "2000DPS": GyroScale.GYRO_SCALE_2000DPS,
}

ACCEL_ODR = {
    "1600HZ": AccelODR.ACCEL_ODR_1600HZ,
    "800HZ": AccelODR.ACCEL_ODR_800HZ,
    "400HZ": AccelODR.ACCEL_ODR_400HZ,
    "200HZ": AccelODR.ACCEL_ODR_200HZ,
    "100HZ": AccelODR.ACCEL_ODR_100HZ,
    "50HZ": AccelODR.ACCEL_ODR_50HZ,
    "25HZ": AccelODR.ACCEL_ODR_25HZ,
    "12.5HZ": AccelODR.ACCEL_ODR_12_5HZ,
    "6.25HZ": AccelODR.ACCEL_ODR_6_25HZ,
    "3.125HZ": AccelODR.ACCEL_ODR_3_125HZ,
    "1.5625HZ": AccelODR.ACCEL_ODR_1_5625HZ,
}

GYRO_ODR = {
    "1600HZ": GyroODR.GYRO_ODR_1600HZ,
    "800HZ": GyroODR.GYRO_ODR_800HZ,
    "400HZ": GyroODR.GYRO_ODR_400HZ,
    "200HZ": GyroODR.GYRO_ODR_200HZ,
    "100HZ": GyroODR.GYRO_ODR_100HZ,
    "50HZ": GyroODR.GYRO_ODR_50HZ,
    "25HZ": GyroODR.GYRO_ODR_25HZ,
    "12.5HZ": GyroODR.GYRO_ODR_12_5HZ,
}

ACCEL_POWER_MODE = {
    "OFF": AccelPowerMode.ACCEL_PWR_OFF,
    "LOW_POWER": AccelPowerMode.ACCEL_PWR_LOW_POWER,
    "LOW_NOISE": AccelPowerMode.ACCEL_PWR_LOW_NOISE,
}

GYRO_POWER_MODE = {
    "OFF": GyroPowerMode.GYRO_PWR_OFF,
    "STANDBY": GyroPowerMode.GYRO_PWR_STANDBY,
    "LOW_NOISE": GyroPowerMode.GYRO_PWR_LOW_NOISE,
}

# Automation trigger constants
CONF_ON_MOTION = "on_motion"
CONF_ON_ORIENTATION_CHANGE = "on_orientation_change"

# Trigger classes for automations
OnMotionTrigger = icm42670_ns.class_("OnMotionTrigger", automation.Trigger.template())
OnOrientationChangeTrigger = icm42670_ns.class_(
    "OnOrientationChangeTrigger", automation.Trigger.template(cg.std_string)
)

CONF_ACCEL_RANGE = "accel_range"
CONF_GYRO_RANGE = "gyro_range"
CONF_ACCEL_ODR = "accel_odr"
CONF_GYRO_ODR = "gyro_odr"
CONF_ACCEL_POWER_MODE = "accel_power_mode"
CONF_GYRO_POWER_MODE = "gyro_power_mode"

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(ICM42670Component),
            cv.Optional(CONF_ACCEL_RANGE, default="2G"): cv.enum(ACCEL_RANGE, upper=True),
            cv.Optional(CONF_GYRO_RANGE, default="2000DPS"): cv.enum(GYRO_RANGE, upper=True),
            cv.Optional(CONF_ACCEL_ODR, default="100HZ"): cv.enum(ACCEL_ODR, upper=True),
            cv.Optional(CONF_GYRO_ODR, default="100HZ"): cv.enum(GYRO_ODR, upper=True),
            cv.Optional(CONF_ACCEL_POWER_MODE, default="LOW_NOISE"): cv.enum(
                ACCEL_POWER_MODE, upper=True
            ),
            cv.Optional(CONF_GYRO_POWER_MODE, default="LOW_NOISE"): cv.enum(
                GYRO_POWER_MODE, upper=True
            ),
            # Automation triggers
            cv.Optional(CONF_ON_MOTION): automation.validate_automation(
                {
                    cv.GenerateID(CONF_TRIGGER_ID): cv.declare_id(OnMotionTrigger),
                    cv.Optional(CONF_THRESHOLD, default=0.5): cv.float_range(min=0.1, max=10.0),
                }
            ),
            cv.Optional(CONF_ON_ORIENTATION_CHANGE): automation.validate_automation(
                {
                    cv.GenerateID(CONF_TRIGGER_ID): cv.declare_id(OnOrientationChangeTrigger),
                }
            ),
        }
    )
    .extend(cv.polling_component_schema("60s"))
    .extend(i2c.i2c_device_schema(0x68))  # Default I2C address for ICM-42670
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await i2c.register_i2c_device(var, config)

    cg.add(var.set_accel_range(config[CONF_ACCEL_RANGE]))
    cg.add(var.set_gyro_range(config[CONF_GYRO_RANGE]))
    cg.add(var.set_accel_odr(config[CONF_ACCEL_ODR]))
    cg.add(var.set_gyro_odr(config[CONF_GYRO_ODR]))
    cg.add(var.set_accel_power_mode(config[CONF_ACCEL_POWER_MODE]))
    cg.add(var.set_gyro_power_mode(config[CONF_GYRO_POWER_MODE]))

    # Handle on_motion automation triggers
    for conf in config.get(CONF_ON_MOTION, []):
        trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID], var)
        await automation.build_automation(trigger, [], conf)
        cg.add(var.set_motion_threshold(conf[CONF_THRESHOLD]))

    # Handle on_orientation_change automation triggers
    for conf in config.get(CONF_ON_ORIENTATION_CHANGE, []):
        trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID], var)
        await automation.build_automation(trigger, [(cg.std_string, "orientation")], conf)
        cg.add(var.set_orientation_detection_enabled(True))
