import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor, uart, esp32, binary_sensor, text_sensor, web_server_base, ota, wifi
from esphome.const import CONF_ID
from esphome.core import CORE

DEPENDENCIES = ["uart", "esp32"]
AUTO_LOAD = ["binary_sensor", "text_sensor", "web_server_base"]
ns = cg.esphome_ns.namespace("mini_auto")
MiniAuto = ns.class_("MiniAuto", cg.Component, uart.UARTDevice)
FIELDS = {
    "trip_coverage": ("%", None, 0),
    "last_trip_km": ("km", "distance", 2),
    "last_trip_consumption": ("Wh/km", None, 1),
    "instant_consumption": ("Wh/km", None, 1),
    "trip_consumption": ("Wh/km", None, 1),
    "total_consumption": ("Wh/km", None, 1),
    "trip_km": ("km", "distance", 2),
    "trip_energy": ("Wh", "energy", 1),
    "trip_duration": ("s", "duration", 0),
    "total_km": ("km", "distance", 2),
    "park_energy": ("Wh", "energy", 1),
    "charge_energy": ("Wh", "energy", 1),
    "voltage": ("V", "voltage", 2),
    "current": ("A", "current", 1),
    "power": ("W", "power", 1),
    "temperature": ("°C", "temperature", 0),
    "soc": ("%", "battery", 1),
    "data_age": ("s", "duration", 1),
    "range_km": ("km", "distance", 0),
    "learned_consumption": ("Wh/km", None, 1),
    "learning_windows": (None, None, 0),
    "radio_distance": ("km", "distance", 2),
}
def reserve_http_clients(config):
    # Eigene REST-/Wartungshandler müssen ihre Clients wie web_server anmelden.
    # Sonst ist der globale lwIP-Pool vor dem HTTP-LRU-Limit erschöpft.
    web_server_base.add_httpd_clients(7, "mini_auto")
    return config

CONFIG_SCHEMA = cv.All(cv.Schema({
    cv.GenerateID(): cv.declare_id(MiniAuto),
    cv.Optional("address", default=1): cv.int_range(min=1, max=99),
    # Explizite Wahl nach Referenzmessung; kein stilles Vorzeichenraten.
    cv.Required("forward_is_discharge"): cv.boolean,
    cv.Optional("poll_interval_ms", default=1000): cv.int_range(min=1000, max=10000),
    cv.Optional("meter_enabled", default=False): cv.boolean,
    cv.Required("board_profile"): cv.one_of("relay_1ch_u", "rs485_can_u"),
    cv.Required("web_username"): cv.All(cv.string_strict, cv.Length(min=1, max=32)),
    cv.Required("web_password"): cv.All(cv.string_strict, cv.Length(min=8, max=64)),
    cv.Required("ota_ids"): cv.ensure_list(cv.use_id(ota.OTAComponent)),
    cv.Optional("fresh"): binary_sensor.binary_sensor_schema(),
    cv.Optional("charging"): binary_sensor.binary_sensor_schema(device_class="battery_charging"),
    cv.Optional("range_valid"): binary_sensor.binary_sensor_schema(),
    cv.Optional("radio_connected"): binary_sensor.binary_sensor_schema(device_class="connectivity"),
    cv.Optional("trip_status"): text_sensor.text_sensor_schema(),
    cv.Optional("range_basis"): text_sensor.text_sensor_schema(),
    **{cv.Optional(k): sensor.sensor_schema(**({"unit_of_measurement":unit} if unit else {}),
          **({"device_class":kind} if kind else {}), accuracy_decimals=digits, state_class="measurement")
       for k, (unit, kind, digits) in FIELDS.items()},
}).extend(uart.UART_DEVICE_SCHEMA).extend(cv.COMPONENT_SCHEMA), reserve_http_clients)

async def to_code(config):
    wifi.request_wifi_scan_results_listener()
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)
    cg.add(var.set_address(config["address"]))
    cg.add(var.set_forward_is_discharge(config["forward_is_discharge"]))
    cg.add(var.set_poll_interval(config["poll_interval_ms"]))
    cg.add(var.set_meter_enabled(config["meter_enabled"]))
    cg.add(var.set_board_profile(config["board_profile"]))
    base = await cg.get_variable(CORE.config["web_server_base"][CONF_ID])
    cg.add_define("USE_WEBSERVER_AUTH")
    cg.add_define("USE_WEBSERVER_AUTH_DIGEST")
    cg.add(base.set_auth_username(config["web_username"]))
    cg.add(base.set_auth_password(config["web_password"]))
    ota.request_ota_state_listeners()
    for ident in config["ota_ids"]:
        updater = await cg.get_variable(ident)
        cg.add(updater.add_state_listener(var))
    for name in FIELDS:
        if name in config:
            sens = await sensor.new_sensor(config[name])
            cg.add(getattr(var, f"set_{name}")(sens))
    for name in ("fresh", "charging", "range_valid", "radio_connected"):
        if name in config:
            sens = await binary_sensor.new_binary_sensor(config[name])
            cg.add(getattr(var, f"set_{name}")(sens))
    for name in ("range_basis", "trip_status"):
        if name in config:
            sens = await text_sensor.new_text_sensor(config[name])
            cg.add(getattr(var, f"set_{name}")(sens))
    esp32.include_builtin_idf_component("esp_http_server")
    esp32.include_builtin_idf_component("json")
