
#ifndef ECAT_MASTER_H
#define ECAT_MASTER_H

#include "ecat_slave.h"

class ecat_master {
public:
  ecat_master(const ecat_master &) = delete;
  ecat_master &operator=(const ecat_master &) = delete;

  ecat_master(int master_index);
  ~ecat_master();

  operator bool() const noexcept { return master_ && domain_; }

  ecat_slave find_slave(int alais, int position, int vendor, int product);
  ecat_slave find_slave(uint16_t pos);

  SlaveInfo get_slave(uint16_t pos);
  std::vector<SlaveInfo> get_slaves();
  std::vector<SyncInfo> get_slave_sync(const SlaveInfo &slave);
  std::vector<PdoEntryReg> get_slave_pdos(const SlaveInfo &slave);

public: //! pdo
  int reg_pdo_entry_list(std::vector<PdoEntryReg> &list);
  char *get_pdo_data(int offset);

public: //! sdo
  int sdo_read(uint16_t pos, uint16_t index, uint8_t subindex, char *data,
               size_t size);
  int sdo_write(uint16_t pos, uint16_t index, uint8_t subindex,
                const char *data, size_t size);

public: //! task
  int activate();
  int deactivate();
  bool is_activate() const { return activate_; }


  template<typename F>
  void run_once(F f) {
      receive_pdo();
      f();
      send_pdo();
  }

  template<typename R, typename S>
  void run_once(R fr, S fs) {
      receive_pdo();
      fr();
      send_pdo();
      fs();
  }

public: //! state
  struct master_state {
      union {
          uint8_t al_states : 4; //! Application-layer states of all slaves
          struct {
              uint8_t init: 1;
              uint8_t preop: 1;
              uint8_t safeop: 1;
              uint8_t op: 1;
          };
      };
      uint8_t link_up : 1; //! true, if at least one Ethernet link is up
  };

  master_state get_state();
  uint8_t get_slave_count();

  [[deprecated("no use")]]
  void call();

private:
  void receive_pdo();
  void send_pdo();

  int set_app_time();

  ec_master_t *master_;
  ec_domain_t *domain_;
  bool activate_ = false;
};

#endif /* ECAT_MASTER_H */
