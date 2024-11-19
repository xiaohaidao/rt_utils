
#include "ecat_slave.h"

// #include <algorithm>
#include <cerrno>
#include <cstdio>
// #include <cstring>
// #include <memory>

#include <ecrt.h>

int ecat_slave::config_dc(SyncEnable assign_activate, uint32_t sync0_cycle_us,
                          int32_t sync0_shift_us, uint32_t sync1_cycle_us,
                          int32_t sync1_shift_us) {

  return ecrt_slave_config_dc(slave_, (uint16_t)assign_activate,
                              sync0_cycle_us * 1000, sync0_shift_us * 1000,
                              sync1_cycle_us * 1000, sync1_shift_us * 1000);
}

// int ecat_slave::config_pdos(ec_sync_info_t *sync_array) {
//   return ecrt_slave_config_pdos(slave_, EC_END, sync_array);
// }

int ecat_slave::config_pdos(const std::vector<SyncInfo> &sync_array) {
  auto sc = slave_;
  for (size_t i = 0; i < sync_array.size(); i++) {
    auto &sync_info = sync_array[i];

    auto index = i;
    if (index == (uint8_t)EC_END) {
      fprintf(stderr, "Invalid sync inidex %d\n", index);
      return -ENOENT;
    }

    if (index >= EC_MAX_SYNC_MANAGERS) {
      fprintf(stderr, "Invalid sync manager index %u!\n", index);
      return -ENOENT;
    }

    auto ret = ecrt_slave_config_sync_manager(
        sc, index, (ec_direction_t)sync_info.dir,
        (ec_watchdog_mode_t)sync_info.watchdog_mode);
    if (ret)
      return ret;

    ecrt_slave_config_pdo_assign_clear(sc, index);

    for (size_t j = 0; j < sync_info.pdos.size(); j++) {
      auto &pdo_info = sync_info.pdos[j];

      ret = ecrt_slave_config_pdo_assign_add(sc, index, pdo_info.index);
      if (ret)
        return ret;

      ecrt_slave_config_pdo_mapping_clear(sc, pdo_info.index);

      for (size_t k = 0; k < pdo_info.entries.size(); k++) {
        auto &entry_info = pdo_info.entries[k];

        ret = ecrt_slave_config_pdo_mapping_add(
            sc, pdo_info.index, entry_info.index, entry_info.subindex,
            entry_info.bit_length);
        if (ret)
          return ret;
      }
    }
  }
  return 0;
}
