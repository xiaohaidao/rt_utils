
#include "ecat_master.h"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <memory>

#include <ecrt.h>

ecat_master::ecat_master(int index)
    : master_(ecrt_request_master(index)),
      domain_(master_ ? ecrt_master_create_domain(master_) : nullptr) {}

ecat_master::~ecat_master() {
  deactivate();
  if (master_)
    ecrt_release_master(master_);
}

ecat_slave ecat_master::find_slave(int alais, int position, int vendor,
                                   int product) {
  ecat_slave slave = {};
  if (!*this) {
    return slave;
  }
  slave.slave_ =
      ecrt_master_slave_config(master_, alais, position, vendor, product);
  return slave;
}

ecat_slave ecat_master::find_slave(uint16_t pos) {
  ecat_slave slave = {};
  if (!*this) {
    return slave;
  }
  ec_slave_info_t slave_info = {};
  int ret = ecrt_master_get_slave(master_, pos, &slave_info);
  if (ret) {
    return slave;
  }
  slave.slave_ =
      ecrt_master_slave_config(master_, slave_info.alias, slave_info.position,
                               slave_info.vendor_id, slave_info.product_code);
  return slave;
}

SlaveInfo ecat_master::get_slave(uint16_t pos) {
  ec_slave_info_t slave = {};
  SlaveInfo info = {};
  int ret = ecrt_master_get_slave(master_, pos, &slave);
  if (ret) {
    info.position = (uint16_t)(-1);
    return {};
  }
  info.alias = slave.alias;
  info.position = slave.position;
  info.vendor_id = slave.vendor_id;
  info.product_code = slave.product_code;
  info.revision_number = slave.revision_number;
  info.serial_number = slave.serial_number;
  info.al_state = slave.al_state;
  info.error_flag = slave.error_flag;
  info.sync_count = slave.sync_count;
  info.sdo_count = slave.sdo_count;
  strncpy(info.name, slave.name, EC_MAX_STRING_LENGTH);
  return info;
}

std::vector<SlaveInfo> ecat_master::get_slaves() {
  std::vector<SlaveInfo> re;

  ec_master_info_t master_info = {};
  int ret = ecrt_master(master_, &master_info);
  if (ret) {
    return {};
  }

  auto n_slave = master_info.slave_count;
  re.resize(n_slave);
  for (size_t i = 0; i < n_slave; ++i) {
    SlaveInfo info = get_slave(i);
    if (info.position == -1) {
      return {};
    }
    re[i] = info;
  }
  return re;
}

std::vector<SyncInfo> ecat_master::get_slave_sync(const SlaveInfo &slave) {
  std::vector<SyncInfo> re(slave.sync_count);
  uint16_t position = slave.position;
  for (size_t i = 0; i < slave.sync_count; ++i) {
    ec_sync_info_t sync = {};
    int ret = ecrt_master_get_sync_manager(master_, position, i, &sync);
    if (ret) {
      return {};
    }
    SyncInfo info = {};
    info.dir = (EcDirection)sync.dir;
    info.watchdog_mode = (EcWatchdogMode)sync.watchdog_mode;
    auto index = i;

    size_t n_pods = sync.n_pdos;
    auto &pdos = info.pdos;
    pdos.resize(n_pods);
    for (size_t j = 0; j < n_pods; ++j) {
      auto pdo_pos = j;
      ec_pdo_info_t pdo = {};
      ret = ecrt_master_get_pdo(master_, position, index, pdo_pos, &pdo);
      if (ret) {
        return {};
      }
      PdoInfo pdo_info = {};
      pdo_info.index = pdo.index;

      size_t n_entry = pdo.n_entries;
      auto &entries = pdo_info.entries;
      entries.resize(n_entry);
      for (size_t k = 0; k < n_entry; ++k) {
        auto entry_pos = k;
        ec_pdo_entry_info_t entry = {};
        ret = ecrt_master_get_pdo_entry(master_, position, index, pdo_pos,
                                        entry_pos, &entry);
        if (ret) {
          return {};
        }
        Entry e = {};
        e.index = entry.index;
        e.subindex = entry.subindex;
        e.bit_length = entry.bit_length;

        entries[k] = e;
      }
      pdos[j] = pdo_info;
    }

    re[i] = info;
  }

  return re;
}

std::vector<PdoEntryReg> ecat_master::get_slave_pdos(const SlaveInfo &slave) {
    std::vector<SyncInfo> syncs = get_slave_sync(slave);

    size_t n = syncs.size();
    std::vector<PdoEntryReg> regs;

    PdoEntryReg reg = {};
    reg.alias = slave.alias;
    reg.position = slave.position;
    reg.product_code = slave.product_code;
    reg.vendor_id = slave.vendor_id;
    for (auto const &sync: syncs) {
        for (auto const &pdo: sync.pdos) {
            for (auto const &entry: pdo.entries) {
                reg.index = entry.index;
                reg.subindex = entry.subindex;
                regs.push_back(reg);
            }
        }
    }
    return regs;
}

int ecat_master::reg_pdo_entry_list(std::vector<PdoEntryReg> &list) {
  ec_pdo_entry_reg_t regs[list.size() + 1] = {};
  std::transform(list.begin(), list.end(), regs,
                 [](auto &x) -> ec_pdo_entry_reg_t {
                   return {x.alias, x.position, x.vendor_id,   x.product_code,
                           x.index, x.subindex, &x.buff_offset};
                 });
  return ecrt_domain_reg_pdo_entry_list(domain_, regs);
}

char *ecat_master::get_pdo_data(int offset) {
  if (!*this) {
    return nullptr;
  }
  size_t size = ecrt_domain_size(domain_);
  char *data = (char *)ecrt_domain_data(domain_); // shared memory
  if (!data) {
    return nullptr;
  }
  if (offset < 0 || (size_t)offset >= size) {
    return nullptr;
  }
  return data + offset;
}

int ecat_master::set_app_time() {
    struct timespec t{};
    clock_gettime(CLOCK_MONOTONIC, &t);
    return ecrt_master_application_time(master_, (uint64_t) t.tv_sec * 1000000000L + t.tv_nsec);
}

int ecat_master::activate() {
  if (!*this) {
    return -1;
  }
  int ret = ecrt_master_activate(master_);
  if (ret) {
      return ret;
  }

  activate_ = true;
  return 0;
}


int ecat_master::deactivate() {
  if (!*this) {
    return -1;
  }
  activate_ = false;
  return ecrt_master_deactivate(master_);
}

void ecat_master::receive_pdo() {
    if (!activate_) {
        return;
    }
  ecrt_master_receive(master_);
  ecrt_domain_process(domain_);
  {
    // check_domain1_state();
    ec_domain_state_t ds;
    ecrt_domain_state(domain_, &ds);
  }
  {
    // // check for master state (optional)
    // ecrt_master_state
    // check_master_state();

    // // check for slave configuration state(s) (optional)
    // ecrt_slave_config_state
    // check_slave_config_states();
    //

  }
}

void ecat_master::send_pdo() {
    if (!activate_) {
        return;
    }
    {
        set_app_time();
        //ecrt_master_sync_reference_clock_to(master_, TIMESPEC2NS(t));
        if(ecrt_master_sync_reference_clock(master_) < 0) {
            fprintf(stderr, "call ecrt_master_sync_reference_clock error\n");
        }
        if(ecrt_master_sync_slave_clocks(master_) < 0) {
            fprintf(stderr, "call ecrt_master_sync_slave_clocks error\n");
        }
    }

    // send process data
    ecrt_domain_queue(domain_);
    ecrt_master_send(master_);
}

/*
static uint32_t sync_ref_counter = 0;

void ecat_master::run_once(int ticks) {
  if (!activate_) {
    return;
  }
  //struct timespec t{};
  //clock_gettime(CLOCK_MONOTONIC, &t);
  //ecrt_master_application_time(master_, TIMESPEC2NS(t));

  // receive process data
  ecrt_master_receive(master_);
  ecrt_domain_process(domain_);

  // check process data state
  {
    // check_domain1_state();
    ec_domain_state_t ds;
    ecrt_domain_state(domain_, &ds);
  }
  {
    // // check for master state (optional)
    // ecrt_master_state
    // check_master_state();

    // // check for slave configuration state(s) (optional)
    // ecrt_slave_config_state
    // check_slave_config_states();
    //

    if (func_recv_)
      func_recv_();

    //if (sync_ref_counter) {
        //sync_ref_counter --;
    //} else {
    struct timespec t{};
        clock_gettime(CLOCK_MONOTONIC, &t);
        ecrt_master_application_time(master_, TIMESPEC2NS(t));
        //ecrt_master_sync_reference_clock_to(master_, TIMESPEC2NS(t));
        if(ecrt_master_sync_reference_clock(master_) < 0) {
            fprintf(stderr, "call ecrt_master_sync_reference_clock error\n");
        }
    //}
    if(ecrt_master_sync_slave_clocks(master_) < 0) {
        fprintf(stderr, "call ecrt_master_sync_slave_clocks error\n");
    }
  }

  // send process data
  ecrt_domain_queue(domain_);
  ecrt_master_send(master_);
  if (func_send_)
    func_send_();
}
 */

void ecat_master::call() {
  ec_master_info_t master_info = {};
  int ret = ecrt_master(master_, &master_info);
  if (!ret) {
    printf("master info: slave_count %d, link_up %d, scan_busy %d, app_time "
           "%lld\n",
           master_info.slave_count, master_info.link_up, master_info.scan_busy,
           master_info.app_time);
  }

  {
    ec_domain_state_t ds;
    if (ecrt_domain_state(domain_, &ds) == 0) {
        printf("    domain: working_counter %d, wc_state %d, redundancy_active %d\n",
           ds.working_counter, ds.wc_state, ds.redundancy_active);

    }
  }

  ec_master_state_t master_state{};
  ret = ecrt_master_state(master_, &master_state);
  if (!ret) {
    printf("    state: slaves_responding %d, al_states %d, link_up %d\n",
           master_state.slaves_responding,
           master_state.al_states,
           master_state.link_up
          );
  }

  ec_master_scan_progress_t process = {};
  ret = ecrt_master_scan_progress(master_, &process);
  if (!ret) {
    printf("    master process: slave_count %d, scan_index %d\n",
           process.slave_count, process.scan_index);
  }

  for (size_t i = 0; i < process.slave_count; ++i) {
    ec_slave_info_t slave = {};
    ret = ecrt_master_get_slave(master_, i, &slave);
    if (!ret) {
      printf("    slave %d: position %d, vendor_id %d, product_code %d, "
             "revision_number %d, serial_number %d, alias %d\n",
             i, slave.position, slave.vendor_id, slave.product_code,
             slave.revision_number, slave.serial_number, slave.alias);
      printf("     current_on_ebus %d, sync_count %d, sdo_count %d, error_flag %d, "
             "al_state %d\n",
             slave.current_on_ebus, slave.sync_count, slave.sdo_count,
             slave.error_flag, slave.al_state);
    }
  }
}
ecat_master::master_state ecat_master::get_state() {
    ec_master_state_t s{};
    auto ret = ecrt_master_state(master_, &s);
    if (ret) {
        fprintf(stderr, "call ecrt_master_state error: %d\n", ret);
    }

    master_state state{};
    state.link_up = s.link_up;
    state.al_states = s.al_states;
    return state;
}

uint8_t ecat_master::get_slave_count() {
    ec_master_scan_progress_t process{};
    auto ret = ecrt_master_scan_progress(master_, &process);
    if (ret) {
        fprintf(stderr, "call ecrt_master_scan_progress error: %d\n", ret);
    }
    return process.slave_count;
}

int ecat_master::sdo_read(uint16_t pos, uint16_t index, uint8_t subindex, char *data,
                         size_t size) {
  if (!*this) {
    fprintf(stderr, "Invalid master handle\n");
    return -ENOENT;
  }

  uint32_t abort = 0;
  size_t recv_size = 0;
  int ret = ecrt_master_sdo_upload(master_, pos, index, subindex,
                                   (uint8_t *)data, size, &recv_size, &abort);
  if (ret < 0) {
    fprintf(stderr, "call ecrt_master_sdo_upload err %d\n", ret);
    return ret;
  }
  return recv_size;
}

int ecat_master::sdo_write(uint16_t pos, uint16_t index, uint8_t subindex, const char *data,
                          size_t size) {
  if (!*this) {
    fprintf(stderr, "Invalid master handle\n");
    return -ENOENT;
  }

  uint32_t abort = 0;
  int ret = ecrt_master_sdo_download(master_, pos, index, subindex,
                                     (const uint8_t *)data, size, &abort);
  if (ret < 0) {
    fprintf(stderr, "call ecrt_master_sdo_download err %d\n", ret);
    return ret;
  }
  return 0;
}
