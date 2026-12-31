import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import uart, output # output for LED output
from esphome.const import CONF_ID

DEPENDENCIES = ["uart"]

CONF_SENSOSTAR_ID = "sensostar_id"
CONF_DATA_LED = "data_led" # data_led output
CONF_EXTENDED_UPDATE_INTERVAL = "extended_update_interval"  # time between passes over the extra values
CONF_EXTENDED_MAX_RETRIES = "extended_max_retries"  # retries per extra value and pass

sensostar = cg.esphome_ns.namespace("sensostar")
SensoStarComponent = sensostar.class_(
    "SensoStarComponent", cg.PollingComponent, uart.UARTDevice
)

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(SensoStarComponent),
            # make data_led available for .yaml file
            cv.Optional(CONF_DATA_LED): cv.use_id(output.BinaryOutput),
            cv.Optional(CONF_EXTENDED_UPDATE_INTERVAL, default="24h"): cv.All(
                cv.positive_time_period_milliseconds,
                cv.Range(min=cv.TimePeriod(minutes=1), max=cv.TimePeriod(days=30)),
            ),
            cv.Optional(CONF_EXTENDED_MAX_RETRIES, default=3): cv.int_range(min=0, max=10),
        }
    )
    .extend(uart.UART_DEVICE_SCHEMA)
    .extend(cv.polling_component_schema("30s"))
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)
    cg.add(var.set_extended_update_interval(config[CONF_EXTENDED_UPDATE_INTERVAL]))
    cg.add(var.set_extended_max_retries(config[CONF_EXTENDED_MAX_RETRIES]))

    # data_led
    if data_led_id := config.get(CONF_DATA_LED):
        data_led = await cg.get_variable(data_led_id)
        cg.add(var.set_data_led(data_led)) # Calls the set_data_led method you define in .h/.cpp