#pragma once
#include <cstdint>
#include <vector>
#include "esphome/components/liontron_ble_adv/liontron_ble_adv.h"

namespace esphome::liontron_ble_adv::testing {

class TestableLiontronBleAdv : public LiontronBleAdv {
 public:
  using LiontronBleAdv::check_online_status_;
  using LiontronBleAdv::publish_device_unavailable_;
};

}  // namespace esphome::liontron_ble_adv::testing
