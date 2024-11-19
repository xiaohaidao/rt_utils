
#ifndef ECAT_UTILS_H
#define ECAT_UTILS_H

#include <cstdint>
#include <vector>

enum EcDirection {
  DIR_INVALID,
  DIR_OUTPUT,
  DIR_INPUT,
  DIR_COUNT,
};

enum EcWatchdogMode {
  WD_DEFAULT,
  WD_ENABLE,
  WD_DISABLE,
};

struct Entry {
  uint16_t index;
  uint8_t subindex;
  uint8_t bit_length;
};

struct PdoInfo {
  uint16_t index;
  std::vector<Entry> entries;
};

struct SyncInfo {
  // uint8_t index;
  EcDirection dir;
  EcWatchdogMode watchdog_mode;
  std::vector<PdoInfo> pdos;
};

struct PdoEntryReg {
  uint16_t alias;
  uint16_t position;
  uint32_t vendor_id;
  uint32_t product_code;
  uint16_t index;
  uint8_t subindex;
  unsigned int buff_offset;
};

struct SlaveInfo {
  uint16_t alias;
  uint16_t position;
  uint32_t vendor_id;
  uint32_t product_code;
  uint32_t revision_number;
  uint32_t serial_number;

  uint8_t al_state : 4;
  uint8_t error_flag : 4;
  uint8_t sync_count;
  uint16_t sdo_count;
  char name[64];
};

enum SyncEnable {
  kSync0Enable = 0x300,
  kSyncAllEnable = 0x700,
};

typedef struct ec_slave_config ec_slave_config_t;
typedef struct ec_master ec_master_t;
typedef struct ec_domain ec_domain_t;
// typedef struct ec_sync_info ec_sync_info_t;

// [index, subindex]
// std::vector<std::pair<uint16_t, uint16_t>>
// sync_to_pdo_reg(const std::vector<SyncInfo> &syncs);

#endif /* ECAT_UTILS_H */
