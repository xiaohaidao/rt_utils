
#include "ecat_utils.h"

std::vector<std::pair<uint16_t, uint16_t>>
sync_to_pdo_reg(const std::vector<SyncInfo> &syncs) {
  std::vector<std::pair<uint16_t, uint16_t>> re;
  for (auto &i : syncs) {
    for (auto &j : i.pdos) {
      for (auto &k : j.entries) {
        re.push_back({k.index, k.subindex});
      }
    }
  }
  return re;
}
