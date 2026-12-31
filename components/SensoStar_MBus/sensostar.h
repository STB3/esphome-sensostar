#pragma once

#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#ifdef USE_SENSOR
#include "esphome/components/sensor/sensor.h"
#endif
#ifdef USE_TEXT_SENSOR
#include "esphome/components/text_sensor/text_sensor.h"
#endif
#include "esphome/components/uart/uart.h"
#include "esphome/components/output/binary_output.h" // LED related

#include <vector>

namespace esphome {
namespace sensostar {

class SensoStarComponent : public PollingComponent, public uart::UARTDevice {
 public:
  SensoStarComponent() = default;

#ifdef USE_SENSOR
  SUB_SENSOR(energy)
  SUB_SENSOR(cooling_energy)
  SUB_SENSOR(volume)
  SUB_SENSOR(power)
  SUB_SENSOR(flow)
  SUB_SENSOR(temperature_flow)
  SUB_SENSOR(temperature_return)
  SUB_SENSOR(temperature_diff)
  // Maximum values reported by the meter (DIF function "maximum")
  SUB_SENSOR(max_power)
  SUB_SENSOR(max_flow)
  SUB_SENSOR(max_temperature_flow)
  SUB_SENSOR(max_temperature_return)
  SUB_SENSOR(max_temperature_diff)
  // Values stored at the last due date (storage number 1)
  SUB_SENSOR(due_date_energy)
  SUB_SENSOR(due_date_volume)
  SUB_SENSOR(operating_days)
#endif

#ifdef USE_TEXT_SENSOR
  SUB_TEXT_SENSOR(status)
  SUB_TEXT_SENSOR(serial_number)
  SUB_TEXT_SENSOR(meter_time)
  SUB_TEXT_SENSOR(due_date)
#endif

  void set_data_led(output::BinaryOutput *data_led) { this->data_led_ = data_led; } // flash LED 
  // Extended readout: time between two passes over all extra values, and retries per item and pass
  void set_extended_update_interval(uint32_t interval_ms) { this->extended_update_interval_ = interval_ms; }
  void set_extended_max_retries(uint8_t retries) { this->extended_max_retries_ = retries; }
  
  void setup() override;
  void dump_config() override;
  void update() override;
  void loop() override;

  float get_setup_priority() const override;

 protected:
  void publish_nans_();
  void flash_data_led_(); // function for flashing the LED on updated values
    
  std::vector<uint8_t> data_;
  uint32_t last_transmission_{0};
  uint16_t last_send_tx_offset_{0};
  uint8_t receiving_{0};
  uint8_t init_state_{0};
  bool trigger_next_{true};
  bool FCB_;

  // ----- Extended readout -----
  // The extra values change rarely. They are read in passes: one single-item request after each
  // normal readout until every configured item has answered (or used up its retries), then the
  // requests pause until extended_update_interval has passed since the start of the pass.
  void build_extra_list_();
  void schedule_extra_(uint32_t now);
  void send_extra_(uint32_t now);
  void extra_result_(bool ok, const char *reason);
  std::vector<uint8_t> extra_ids_;      // item IDs of the configured extra sensors
  std::vector<uint8_t> extra_fails_;    // failures per item in the current pass
  std::vector<uint8_t> extra_pending_;  // indexes into extra_ids_ still to be read in this pass
  uint8_t extra_current_{0};            // index of the item of the request in flight
  uint32_t extra_pass_start_{0};
  bool extra_pass_running_{false};
  bool extra_pass_done_once_{false};
  uint32_t extra_due_{0};
  bool extra_active_{false};
  uint32_t extended_update_interval_{24UL * 60 * 60 * 1000};
  uint8_t extended_max_retries_{3};

  output::BinaryOutput *data_led_{nullptr}; // LED related
  uint32_t data_led_off_time_{0}; // LED related
};

}  // namespace sensostar
}  // namespace esphome

