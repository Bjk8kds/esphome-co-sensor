import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor, uart
from esphome.const import (
    CONF_ID,
    CONF_UPDATE_INTERVAL,
    DEVICE_CLASS_CARBON_MONOXIDE,
    STATE_CLASS_MEASUREMENT,
    UNIT_PARTS_PER_MILLION,
)

FINAL_VALIDATE_SCHEMA = uart.final_validate_device_schema(
    "gb5141_co",
    baud_rate=9600,
    require_rx=True,
    data_bits=8,
    parity="NONE",
    stop_bits=1,
)

CONF_CO = "co"
CONF_MODE = "mode"

DEPENDENCIES = ["uart"]

gb5141_co_ns = cg.esphome_ns.namespace("gb5141_co")
GB5141COSensor = gb5141_co_ns.class_("GB5141COSensor", cg.Component, uart.UARTDevice)
GB5141COMode = gb5141_co_ns.enum("GB5141COMode")

MODES = {
    "PASSIVE": GB5141COMode.MODE_PASSIVE,
    "QA": GB5141COMode.MODE_QA,
}


def validate_update_interval(config):
    """Validate update interval for Q&A mode"""
    if config.get(CONF_MODE) == "QA" and CONF_UPDATE_INTERVAL in config:
        interval_ms = config[CONF_UPDATE_INTERVAL].total_milliseconds
        if interval_ms < 5000:  # 5 seconds minimum
            interval_seconds = interval_ms / 1000
            raise cv.Invalid(
                f"update_interval must be at least 5s for Q&A mode. "
                f"You set {interval_seconds}s."
            )
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(GB5141COSensor),
            cv.Optional(CONF_MODE, default="PASSIVE"): cv.enum(MODES, upper=True),
            cv.Optional(CONF_UPDATE_INTERVAL): cv.positive_time_period_milliseconds,
            cv.Optional(CONF_CO): sensor.sensor_schema(
                unit_of_measurement=UNIT_PARTS_PER_MILLION,
                icon="mdi:molecule-co",
                accuracy_decimals=1,  # resolution 0.1 ppm
                device_class=DEVICE_CLASS_CARBON_MONOXIDE,
                state_class=STATE_CLASS_MEASUREMENT,
            ),
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(uart.UART_DEVICE_SCHEMA),
    validate_update_interval,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)

    cg.add(var.set_mode(config[CONF_MODE]))

    # For Q&A mode, use configured interval or default 60s.
    # For PASSIVE mode, update_interval is ignored (sensor sends data every 0.55s).
    if config[CONF_MODE] == "QA":
        if CONF_UPDATE_INTERVAL in config:
            cg.add(var.set_update_interval(config[CONF_UPDATE_INTERVAL].total_milliseconds))
        else:
            cg.add(var.set_update_interval(60000))

    if CONF_CO in config:
        sens = await sensor.new_sensor(config[CONF_CO])
        cg.add(var.set_co_sensor(sens))

