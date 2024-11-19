
#ifndef ECAT_SLAVE_H
#define ECAT_SLAVE_H

#include "ecat_utils.h"

class ecat_slave {
public:
  ecat_slave() : slave_(nullptr) {}
  explicit ecat_slave(ec_slave_config_t *slave) : slave_(slave) {}

public:
  int config_dc(SyncEnable assign_activate, uint32_t sync0_cycle_us,
                int32_t sync0_shift_us, uint32_t sync1_cycle_us = 0,
                int32_t sync1_shift_us = 0);

public:
  int config_pdos(const std::vector<SyncInfo> &sync_array);
  // int config_pdos(ec_sync_info_t *sync_array);
  operator bool() const noexcept { return slave_; }

private:
  ec_slave_config_t *slave_;
  friend class ecat_master;
};

#endif /* ECAT_SLAVE_H */
