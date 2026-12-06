import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor, uart
from esphome.const import (
    CONF_ID,
    CONF_UPDATE_INTERVAL,
    DEVICE_CLASS_CARBON_MONOXIDE,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    UNIT_PARTS_PER_MILLION,
)

FINAL_VALIDATE_SCHEMA = uart.final_validate_device_schema(
    "sc16_co",
    baud_rate=9600,
    require_rx=True,
    data_bits=8,
    parity="NONE",
    stop_bits=1,
)

CONF_CO = "co"
CONF_ALARM_THRESHOLD = "alarm_threshold"

DEPENDENCIES = ["uart"]

sc16_co_ns = cg.esphome_ns.namespace("sc16_co")
SC16COSensor = sc16_co_ns.class_("SC16COSensor", cg.Component, uart.UARTDevice)


def validate_config(config):
    """Validate Q&A mode settings"""
    if CONF_UPDATE_INTERVAL in config:
        interval_ms = config[CONF_UPDATE_INTERVAL].total_milliseconds
        if interval_ms < 5000:  # 5 seconds minimum
            interval_seconds = interval_ms / 1000
            raise cv.Invalid(
                f"update_interval must be at least 5s for Q&A mode. "
                f"You set {interval_seconds}s. "
                "For real-time monitoring, remove update_interval to use Initiative mode."
            )
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(SC16COSensor),
            cv.Optional(CONF_UPDATE_INTERVAL): cv.positive_time_period_milliseconds,
            cv.Optional(CONF_CO): sensor.sensor_schema(
                unit_of_measurement=UNIT_PARTS_PER_MILLION,
                icon="mdi:molecule-co",
                accuracy_decimals=0,  # resolution 1 ppm
                device_class=DEVICE_CLASS_CARBON_MONOXIDE,
                state_class=STATE_CLASS_MEASUREMENT,
            ),
            # Datasheet Table 4/5: Byte6-7 = alarm concentration (Pin 5 alarm set point)
            cv.Optional(CONF_ALARM_THRESHOLD): sensor.sensor_schema(
                unit_of_measurement=UNIT_PARTS_PER_MILLION,
                icon="mdi:alarm-light-outline",
                accuracy_decimals=0,
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ),
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(uart.UART_DEVICE_SCHEMA),
    validate_config,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)

    # If update_interval is set, use Q&A mode
    # If not set, use Initiative (active upload) mode
    if CONF_UPDATE_INTERVAL in config:
        cg.add(var.set_update_interval(config[CONF_UPDATE_INTERVAL].total_milliseconds))
        cg.add(var.set_qa_mode_enabled(True))
    else:
        cg.add(var.set_qa_mode_enabled(False))

    if CONF_CO in config:
        sens = await sensor.new_sensor(config[CONF_CO])
        cg.add(var.set_co_sensor(sens))

    if CONF_ALARM_THRESHOLD in config:
        sens = await sensor.new_sensor(config[CONF_ALARM_THRESHOLD])
        cg.add(var.set_alarm_threshold_sensor(sens))
