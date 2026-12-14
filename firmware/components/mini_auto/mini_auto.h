#pragma once
#include "esphome/core/component.h"
#include "esphome/core/preferences.h"
#include "esphome/components/uart/uart.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/web_server_base/web_server_base.h"
#include "esphome/components/ota/ota_backend.h"
#include "esphome/components/mqtt/mqtt_client.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "kg_protocol.h"
#include "settings.h"
#include "trip_computer.h"
#include "esphome/components/wifi/wifi_component.h"
#include <atomic>
#include <mutex>

namespace esphome { namespace mini_auto {
class MiniAuto;
class PublicApi final : public AsyncWebHandler {
 public:
  explicit PublicApi(MiniAuto *owner) : owner_(owner) {}
  bool canHandle(AsyncWebServerRequest *req) const override;
  void handleRequest(AsyncWebServerRequest *req) override;
 private:
  MiniAuto *owner_;
};
class MiniAuto : public Component, public uart::UARTDevice, public AsyncWebHandler, public ota::OTAStateListener, public wifi::WiFiScanResultsListener {
 public:
  void setup() override;
  void on_wifi_scan_results(const wifi::wifi_scan_vector_t<wifi::WiFiScanResult> &results) override;
  void loop() override;
  void on_shutdown() override;
  float get_setup_priority() const override { return setup_priority::AFTER_WIFI + 1.0f; }
  bool canHandle(AsyncWebServerRequest *req) const override;
  void handleRequest(AsyncWebServerRequest *req) override;
  void handleBody(AsyncWebServerRequest *req, uint8_t *data, size_t len, size_t index, size_t total) override;
  bool isRequestHandlerTrivial() const override { return false; }
  void on_ota_state(ota::OTAState state, float progress, uint8_t error) override;
  void set_address(unsigned value) { settings_.address = value; }
  void set_forward_is_discharge(bool value) { settings_.forward_is_discharge = value; }
  void set_poll_interval(uint32_t value) { settings_.poll_ms = value; }
  void set_meter_enabled(bool value) { settings_.enabled = value; }
  void set_board_profile(const char *profile) { board_profile_ = profile; }
  void set_fresh(binary_sensor::BinarySensor *s) { fresh_ = s; }
  void set_charging(binary_sensor::BinarySensor *s) { charging_ = s; }
  void set_range_valid(binary_sensor::BinarySensor *s) { range_valid_ = s; }
  void set_radio_connected(binary_sensor::BinarySensor *s) { radio_connected_ = s; }
  void set_trip_status(text_sensor::TextSensor *s) { trip_status_ = s; }
  void set_range_basis(text_sensor::TextSensor *s) { range_basis_ = s; }
#define MINI_SENSOR(name) void set_##name(sensor::Sensor *s) { name##_ = s; } sensor::Sensor *name##_{nullptr};
  MINI_SENSOR(voltage) MINI_SENSOR(current) MINI_SENSOR(power)
  MINI_SENSOR(temperature) MINI_SENSOR(soc) MINI_SENSOR(data_age)
  MINI_SENSOR(instant_consumption) MINI_SENSOR(trip_consumption) MINI_SENSOR(total_consumption) MINI_SENSOR(trip_coverage) MINI_SENSOR(last_trip_km) MINI_SENSOR(last_trip_consumption)
  MINI_SENSOR(trip_km) MINI_SENSOR(trip_energy) MINI_SENSOR(trip_duration) MINI_SENSOR(total_km) MINI_SENSOR(park_energy) MINI_SENSOR(charge_energy)
  MINI_SENSOR(range_km) MINI_SENSOR(learned_consumption) MINI_SENSOR(learning_windows) MINI_SENSOR(radio_distance)
#undef MINI_SENSOR
 protected:
  friend class PublicApi;
  void snapshot_();
  std::string maintenance_snapshot_(const std::string &telemetry);
  void apply_pending_();
  void load_access_();
  void load_mqtt_();
  void load_range_();
  void load_computer_();
  void save_computer_(bool force);
  void publish_computer_(uint64_t now);
  std::string computer_fields_(uint64_t now);
  void scan_request_(AsyncWebServerRequest *req);
  void apply_scan_();
  void apply_range_pending_();
  void range_request_(AsyncWebServerRequest *req);
  void radio_request_(AsyncWebServerRequest *req, bool begin);
  void save_range_(bool force);
  void publish_range_(double soc,bool fresh,uint64_t now);
  std::string range_fields_(double soc,bool fresh,uint64_t age,uint64_t now);
  void restart_for_access_();
  void invalidate_();
  void set_home_network_();
  void restart_home_network_();
  bool csrf_ok_(AsyncWebServerRequest *req) const;
  void settings_request_(AsyncWebServerRequest *req);
  static void reply_(AsyncWebServerRequest *req, int status, const char *type, const std::string &body);
  ::mini_auto_core::Settings settings_{}, pending_settings_{};
  ESPPreferenceObject preference_;
  ESPPreferenceObject access_preference_;
  ::mini_auto_core::AccessSettings access_{}, pending_access_{};
  bool access_pending_{false}, access_restart_{false};
  ::mini_auto_core::MqttSettings mqtt_settings_{}, pending_mqtt_{};
  ESPPreferenceObject mqtt_preference_;
  bool mqtt_pending_{false};
  ::mini_auto_core::TripComputer computer_;
  ESPPreferenceObject computer_preference_;
  bool computer_dirty_{false};
  uint64_t computer_saved_at_{0};
  bool scan_pending_{false},scan_waiting_{false};
  uint64_t scan_at_{0};
  std::string scan_json_{"{\"state\":\"idle\",\"networks\":[]}"};
  ::mini_auto_core::RangeEngine range_engine_;
  ESPPreferenceObject range_preference_;
  ::mini_auto_core::RangeConfig pending_range_{};
  bool range_pending_{false},range_reset_{false},range_dirty_{false};
  uint64_t range_saved_at_{0};
  binary_sensor::BinarySensor *range_valid_{nullptr}, *radio_connected_{nullptr};
  text_sensor::TextSensor *range_basis_{nullptr}, *trip_status_{nullptr};
  std::string radio_session_,radio_session_request_,radio_result_{"Noch keine Fahrtübertragung"};
  uint64_t radio_session_at_{0},radio_queued_at_{0},radio_queue_rate_at_{0};
  bool radio_begin_pending_{false},radio_pending_{false};
  ::mini_auto_core::RadioSample pending_radio_{};
  bool pending_{false};
  uint64_t last_save_ms_{0};
  std::string apply_status_{"Keine Änderungen"};
  bool waiting_{false}, have_sample_{false};
  uint32_t requested_at_{0}, published_at_{0}, settings_attempted_at_{0};
  uint64_t sample_at_{0}, settings_at_{0};
  bool have_settings_{false}, charging_state_{false};
  binary_sensor::BinarySensor *fresh_{nullptr}, *charging_{nullptr};
  unsigned expected_{0};
  uint64_t sequence_{0}, rx_bytes_{0}, invalid_frames_{0}, timeout_count_{0};
  double capacity_ah_{0};
  ::mini_auto_core::Framer framer_;
  ::mini_auto_core::Reading reading_;
  std::string boot_id_, device_id_, info_json_, telemetry_json_, status_json_, last_frame_, csrf_;
  const char *board_profile_{"unknown"};
  std::atomic<bool> updating_{false};
  ota::OTAState ota_state_{ota::OTA_ABORT};
  float ota_progress_{0};
  uint8_t ota_error_{0};
  std::string body_;
  AsyncWebServerRequest *body_request_{nullptr};
  bool body_invalid_{false}, server_active_{false};
  PublicApi public_api_{this};
  std::mutex mutex_;
};
}}  // namespace esphome::mini_auto
