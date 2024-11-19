
#include <stdio.h>

// int main(int argv, char **argc) { return 0; }

#include <unistd.h>

#include <ecrt.h>
// #include <evl/thread.h>
// #include <evl/timer.h>
// #include <evl/clock.h>
// #include <evl/proxy.h>

#include <system_error>

#include "ecat.h"
#include "timer_rt_thread.h"

// static unsigned off_dig_out0 = 0;
// static unsigned off_dig_out1 = 0;
// static unsigned off_dig_out2 = 0;
// static unsigned off_dig_out3 = 0;
// static unsigned off_dig_out4 = 0;
// static unsigned off_dig_out5 = 0;
// const static ec_pdo_entry_reg_t domain1_regs[] = {
//     {0, 0, 0x00000a62, 0x00000c40, 0x6040, 0x00, &off_dig_out0},
//     {0, 0, 0x00000a62, 0x00000c40, 0x607a, 0x00, &off_dig_out1},
//     {0, 0, 0x00000a62, 0x00000c40, 0x60ff, 0x00, &off_dig_out2},
//     {0, 0, 0x00000a62, 0x00000c40, 0x6060, 0x00, &off_dig_out3},
//     {0, 0, 0x00000a62, 0x00000c40, 0x6840, 0x00, &off_dig_out4},
//     {0, 0, 0x00000a62, 0x00000c40, 0x687a, 0x00, &off_dig_out5},
//     {}};

static std::vector<PdoEntryReg> domain1_regs = {
    {0, 0, 0x00000a62, 0x00000c40, 0x6040, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x607a, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x60ff, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x6060, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x6840, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x687a, 0x00},
};
static std::vector<PdoEntryReg> servo_regs = {
    // output
    {0, 0, 0x00000a62, 0x00000c40, 0x6040, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x607a, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x6060, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x60ff, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x60b2, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x6071, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x6080, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x6085, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x5003, 0x01},
    {0, 0, 0x00000a62, 0x00000c40, 0x5003, 0x02},
    {0, 0, 0x00000a62, 0x00000c40, 0x5003, 0x03},
    {0, 0, 0x00000a62, 0x00000c40, 0x5003, 0x05},
    {0, 0, 0x00000a62, 0x00000c40, 0x5003, 0x06},
    {0, 0, 0x00000a62, 0x00000c40, 0x5003, 0x07},
    {0, 0, 0x00000a62, 0x00000c40, 0x5003, 0x09},
    {0, 0, 0x00000a62, 0x00000c40, 0x5003, 0x0a},
    {0, 0, 0x00000a62, 0x00000c40, 0x5003, 0x0b},
    {0, 0, 0x00000a62, 0x00000c40, 0x5003, 0x0c},
    {0, 0, 0x00000a62, 0x00000c40, 0x5003, 0x0d},
    {0, 0, 0x00000a62, 0x00000c40, 0x60c6, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x6410, 0x01},
    // input
    {0, 0, 0x00000a62, 0x00000c40, 0x6041, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x6064, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x6061, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x606c, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x6077, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x6075, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x6076, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x603f, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x6079, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x6078, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x5000, 0x02},
    {0, 0, 0x00000a62, 0x00000c40, 0x5000, 0x03},
    {0, 0, 0x00000a62, 0x00000c40, 0x5000, 0x06},
    {0, 0, 0x00000a62, 0x00000c40, 0x5000, 0x07},
    {0, 0, 0x00000a62, 0x00000c40, 0x5000, 0x08},
    {0, 0, 0x00000a62, 0x00000c40, 0x5002, 0x01},
    {0, 0, 0x00000a62, 0x00000c40, 0x5002, 0x02},
    {0, 0, 0x00000a62, 0x00000c40, 0x5002, 0x03},
    {0, 0, 0x00000a62, 0x00000c40, 0x5002, 0x04},
    {0, 0, 0x00000a62, 0x00000c40, 0x5002, 0x05},
    {0, 0, 0x00000a62, 0x00000c40, 0x5002, 0x06},
    {0, 0, 0x00000a62, 0x00000c40, 0x5002, 0x07},
    {0, 0, 0x00000a62, 0x00000c40, 0x6062, 0x00},
    {0, 0, 0x00000a62, 0x00000c40, 0x606B, 0x00},
};

/* Master 0, Slave 0, "CR NC"
 * Vendor ID:       0x00000a62
 * Product code:    0x00000c40
 * Revision number: 0x0002005b
 */

// ec_pdo_entry_info_t slave_0_pdo_entries[] = {
//     {0x6040, 0x00, 16}, /* Control Word */
//     {0x607a, 0x00, 32}, /* Target Position */
//     {0x60ff, 0x00, 32}, /* Target Velocity */
//     {0x6060, 0x00, 8},  /* Modes of Operation */
//     {0x6840, 0x00, 16}, /* Control Word */
//     {0x687a, 0x00, 32}, /* Target Position */
//     {0x68ff, 0x00, 32}, /* Target Velocity */
//     {0x6860, 0x00, 8},  /* Modes of Operation */
//     {0x6041, 0x00, 16}, /* Status Word */
//     {0x6064, 0x00, 32}, /* Position Actual Value */
//     {0x606c, 0x00, 32}, /* Velocity Actual Value */
//     {0x6061, 0x00, 8},  /* Modes of Operation Display */
//     {0x6841, 0x00, 16}, /* Status Word */
//     {0x6864, 0x00, 32}, /* Position Actual Value */
//     {0x686c, 0x00, 32}, /* Velocity Actual Value */
//     {0x6861, 0x00, 8},  /* Modes of Operation Display */
// };

// ec_pdo_info_t slave_0_pdos[] = {
//     {0x1600, 4, slave_0_pdo_entries + 0},  /* RxPDO */
//     {0x1610, 4, slave_0_pdo_entries + 4},  /* RxPDO */
//     {0x1a00, 4, slave_0_pdo_entries + 8},  /* TxPDO */
//     {0x1a10, 4, slave_0_pdo_entries + 12}, /* TxPDO */
// };

// ec_sync_info_t slave_0_syncs[] = {
//     {0, EC_DIR_OUTPUT, 0, NULL, EC_WD_DISABLE},
//     {1, EC_DIR_INPUT, 0, NULL, EC_WD_DISABLE},
//     {2, EC_DIR_OUTPUT, 2, slave_0_pdos + 0, EC_WD_ENABLE},
//     {3, EC_DIR_INPUT, 2, slave_0_pdos + 2, EC_WD_DISABLE},
//     {0xff}};
//

/* Master 0, Slave 0, "CR NC"
 * Vendor ID:       0x00000a62
 * Product code:    0x00000c40
 * Revision number: 0x0002005b
 */

/*
 *ec_pdo_entry_info_t slave_0_pdo_entries[] = {
 *    {0x6040, 0x00, 16}, [> Control Word <]
 *    {0x607a, 0x00, 32}, [> Target Position <]
 *    {0x6060, 0x00, 8}, [> Modes of Operation <]
 *    {0x60ff, 0x00, 32}, [> Target Velocity <]
 *    {0x60b2, 0x00, 16}, [> Torque Offset <]
 *    {0x6071, 0x00, 16}, [> Target torque <]
 *    {0x6080, 0x00, 32}, [> Max motor speed <]
 *    {0x6085, 0x00, 32}, [> Quickstop Declaration <]
 *    {0x5003, 0x01, 16}, [> SubIndex 001 <]
 *    {0x5003, 0x02, 16}, [> SubIndex 002 <]
 *    {0x5003, 0x03, 16}, [> SubIndex 003 <]
 *    {0x5003, 0x05, 16}, [> SubIndex 005 <]
 *    {0x5003, 0x06, 16}, [> SubIndex 006 <]
 *    {0x5003, 0x07, 16}, [> SubIndex 007 <]
 *    {0x5003, 0x09, 16}, [> SubIndex 009 <]
 *    {0x5003, 0x0a, 16}, [> SubIndex 010 <]
 *    {0x5003, 0x0b, 16}, [> SubIndex 011 <]
 *    {0x5003, 0x0c, 16}, [> SubIndex 012 <]
 *    {0x5003, 0x0d, 16}, [> SubIndex 013 <]
 *    {0x60c6, 0x00, 32}, [> Max deceleration <]
 *    {0x6041, 0x00, 16}, [> Status Word <]
 *    {0x6064, 0x00, 32}, [> Position Actual Value <]
 *    {0x6061, 0x00, 8}, [> Modes of Operation Display <]
 *    {0x606c, 0x00, 32}, [> Velocity Actual Value <]
 *    {0x6077, 0x00, 16}, [> Torque Actual Value <]
 *    {0x6075, 0x00, 32}, [> Motor rated current <]
 *    {0x6076, 0x00, 32}, [> Motor rated torque <]
 *    {0x603f, 0x00, 16}, [> Error Code <]
 *    {0x6079, 0x00, 32}, [> DC link circuit voltage <]
 *    {0x6078, 0x00, 16}, [> Current actual value <]
 *    {0x5000, 0x02, 16}, [> SubIndex 002 <]
 *    {0x5000, 0x03, 16}, [> SubIndex 003 <]
 *    {0x5000, 0x06, 16}, [> SubIndex 006 <]
 *    {0x5000, 0x07, 16}, [> SubIndex 007 <]
 *    {0x5000, 0x08, 16}, [> SubIndex 008 <]
 *    {0x5002, 0x01, 32}, [> SubIndex 001 <]
 *    {0x5002, 0x02, 32}, [> SubIndex 002 <]
 *    {0x5002, 0x03, 32}, [> SubIndex 003 <]
 *    {0x5002, 0x04, 32}, [> SubIndex 004 <]
 *    {0x5002, 0x05, 32}, [> SubIndex 005 <]
 *    {0x5002, 0x06, 16}, [> SubIndex 006 <]
 *    {0x6062, 0x00, 32}, [> Position demand value <]
 *    {0x606b, 0x00, 32}, [> Velocity demand value <]
 *};
 *
 *ec_pdo_info_t slave_0_pdos[] = {
 *    {0x1600, 20, slave_0_pdo_entries + 0}, [> RxPDO <]
 *    {0x1a00, 23, slave_0_pdo_entries + 20}, [> TxPDO <]
 *};
 *
 *ec_sync_info_t slave_0_syncs[] = {
 *    {0, EC_DIR_OUTPUT, 0, NULL, EC_WD_DISABLE},
 *    {1, EC_DIR_INPUT, 0, NULL, EC_WD_DISABLE},
 *    {2, EC_DIR_OUTPUT, 1, slave_0_pdos + 0, EC_WD_ENABLE},
 *    {3, EC_DIR_INPUT, 1, slave_0_pdos + 1, EC_WD_DISABLE},
 *    {0xff}
 *};
 */

static std::vector<SyncInfo> slave_0_syncs = {
    {DIR_OUTPUT, WD_DISABLE, {}},
    {DIR_INPUT, WD_DISABLE, {}},
    {DIR_OUTPUT,
     WD_ENABLE,
     {
         {0x1600,
          {
              {0x6040, 0x00, 16}, /* Control Word */
              {0x607a, 0x00, 32}, /* Target Postion */
              {0x6060, 0x00, 8},  /* Modes of Operation */
              {0x60ff, 0x00, 32},  /* Target velocity1 */
              {0x60b2, 0x00, 16},  /* Torque offset1 */
              {0x6071, 0x00, 16},  /* Target Torque1 */
              {0x6080, 0x00, 32},  /* Max Motor Speed1 */
              {0x6085, 0x00, 32},  /* Max QuickStop Acc1 */
              {0x5003, 0x01, 16},  /* Led */
              {0x5003, 0x02, 16},  /* BrakeControl */
              {0x5003, 0x03, 16},  /* EnableDirection */
              {0x5003, 0x05, 16},  /* Switch */
              {0x5003, 0x06, 16},  /* Limit */
              {0x5003, 0x07, 16},  /* SoftReset */
              {0x5003, 0x09, 16},  /* PostionIgnore */
              {0x5003, 0x0a, 16},  /* CollisionSync */
              {0x5003, 0x0b, 16},  /* Dynamic Torque Feedforward */
              {0x5003, 0x0c, 16},  /* SuppressionSwitch */
              {0x5003, 0x0d, 16},  /* FeedForwardRatio */
              {0x60c6, 0x00, 32},  /* Max Deceleration */
          }},                     /* RxPDO */
         /*
          *{0x1610,
          * {
          *     {0x6840, 0x00, 16}, [> Control Word <]
          *     {0x687a, 0x00, 32}, [> Target Position <]
          *     {0x68ff, 0x00, 32}, [> Target Velocity <]
          *     {0x6860, 0x00, 8},  [> Modes of Operation <]
          * }},                     [> RxPDO <]
          */

     }},
    {DIR_INPUT,
     WD_DISABLE,
     {
         {0x1a00,
          {
              {0x6041, 0x00, 16}, /* Status Word */
              {0x6064, 0x00, 32}, /* Position Actual Value */
              {0x6061, 0x00, 8},  /* Modes of Operation Display */
              {0x606c, 0x00, 32}, /* Velocity Actual Value */
              {0x6077, 0x00, 16}, /* Torque Actual value1 */
              {0x6075, 0x00, 32}, /* Motor Rated Current */
              {0x6076, 0x00, 32}, /* Motor Rated Torque1 */
              {0x603f, 0x00, 16}, /* Error Code1 */
              {0x6079, 0x00, 32}, /* DC Link Voltage */
              {0x6078, 0x00, 16}, /* Current Actual Value */
              {0x5000, 0x02, 16}, /* PowerStatus */
              {0x5000, 0x03, 16}, /* BusMode */
              {0x5000, 0x06, 16}, /* DriveTemp */
              {0x5000, 0x07, 16}, /* ServoVersion */
              {0x5000, 0x08, 16}, /* BreathNum */
              {0x5002, 0x01, 32}, /* fIa */
              {0x5002, 0x02, 32}, /* fIc */
              {0x5002, 0x03, 32}, /* MainEncoder */
              {0x5002, 0x04, 32}, /* AuxEncoder */
              {0x5002, 0x05, 32}, /* EncZeroPos */
              {0x5002, 0x06, 16}, /* ModeSwitchCompleted */
              {0x6062, 0x00, 32}, /* Postion Demand Value */
              {0x606b, 0x00, 32}, /* Postion VelocityDemandValue */
          }},                     /* TxPDO */
         /*
          *{0x1a10,
          * {
          *     {0x6841, 0x00, 16}, [> Status Word <]
          *     {0x6864, 0x00, 32}, [> Position Actual Value <]
          *     {0x686c, 0x00, 32}, [> Velocity Actual Value <]
          *     {0x6861, 0x00, 8},  [> Modes of Operation Display <]
          * }}, [> TxPDO <]
          */
     }},

};

struct Test {
  Test()
      // : t("ecat1", 10000,
      //     [](int t) { printf("enter thread ...... t %d\n", t); }) {}
      : t("ecat1", 10000, [this](int ticks) {
          if (ticks > 1) {
            fprintf(stdout, "timer overrun! %d ticks late\n", ticks - 1);
          }
          printf("timer_state us: %07dus, min: %07dus, max %07dus; ",
                 t.timer_state().current_us, t.timer_state().min_us,
                 t.timer_state().max_us);
          printf("current us: %dus, min: %dus, max %dus\n",
                 t.app_state().current_us, t.app_state().min_us,
                 t.app_state().max_us);
        }) {}

  timer_rt_thread t;
};

int ecat_main() {
  ecat_master master(0);
  if (!master) {
    fprintf(stderr, "ethercat master start error\n");
    return -1;
  }
  master.call();

  auto slave = master.find_slave(0, 0, 0x00000a62, 0x00000c40);
  if (!slave) {
    fprintf(stderr, "ethercat slave get error\n");
    return -1;
  }

  if (slave.config_pdos(slave_0_syncs)) {
    fprintf(stderr, "Failed to configure PDOs.\n");
    return -1;
  }

  if (slave.config_dc(kSync0Enable, 4000, 2000)) {
    fprintf(stderr, "Failed to configure dc.\n");
    return -1;
  }
  master.call();

  std::vector<PdoEntryReg> regs;
  for (auto &i : slave_0_syncs) {
    for (auto &j : i.pdos) {
      for (auto &k : j.entries) {
        regs.push_back({0, 0, 0x00000a62, 0x00000c40, k.index, k.subindex});
      }
    }
  }

  if (master.reg_pdo_entry_list(regs)) {
    fprintf(stderr, "PDO entry registration failed!\n");
    return -1;
  }

  master.call();

  printf("begin activate\n");
  int countcc = 0;
  if (master.activate()) {
    return -1;
  }
  timer_rt_thread t("ecat", 4000, [&master](int t) { master.run_once([]() {}); });
  char dddd[128];
  char *process_data = master.get_pdo_data(regs[30].buff_offset);
  while (true) {
    master.call();
    if (master.sdo_read(0, 0x6064, 0x00, dddd, 4) < 0) {
        printf("sdo read error\n");
    }
    printf("data %d:%d\n", *reinterpret_cast<int*>(dddd), *reinterpret_cast<short*>(process_data));
    usleep(1000000);
  }
  t.thread().join();
  return 0;
}

int rt_main() {
  int count1 = 0;
  timer_rt_thread t =
      timer_rt_thread("test", 1000000, [&t, &count1](int ticks) {
        auto &count = count1;
        if (ticks > 1) {
          fprintf(stdout, "timer overrun! %d ticks late\n", ticks - 1);
        }
        printf("timer_state us: %07dus, min: %07dus, max %07dus; ",
               t.timer_state().current_us, t.timer_state().min_us,
               t.timer_state().max_us);
        printf("current us: %dus, min: %dus, max %dus\n",
               t.app_state().current_us, t.app_state().min_us,
               t.app_state().max_us);
        if (count++ > 10) {
          t.exit();
        }
      });

  int count2 = 0;
  timer_rt_thread tt =
      timer_rt_thread("test", 1000000, [&tt, &count2](int ticks) {
        auto &t = tt;
        auto &count = count2;
        if (ticks > 1) {
          fprintf(stdout, "timer overrun! %d ticks late\n", ticks - 1);
        }
        printf("1timer_state us: %07dus, min: %07dus, max %07dus; ",
               t.timer_state().current_us, t.timer_state().min_us,
               t.timer_state().max_us);
        printf("1current us: %dus, min: %dus, max %dus\n",
               t.app_state().current_us, t.app_state().min_us,
               t.app_state().max_us);
        if (count++ > 10) {
          t.exit();
        }
      });
  tt.thread().join();
  t.thread().join();
  return 0;
}

int main(int argc, char *argv[]) {
  // rt_main();
  ecat_main();
}
