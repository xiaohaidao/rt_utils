
#ifndef ECAT_SLAVE_H
#define ECAT_SLAVE_H

#include "ecat_utils.h"


/**
 * @brief CiA402 Control Word
 *
 *  reference:
 *      1. CiA® 402-CANopen Drives and Motion Control Profile
 *      2. SilverLode™ CANopen® User Manual
 *
```mermaid
flowchart TD
subgraph Fault
    A7["Fault Reaction Active (7)"]
    A8["Fault (8)"]
    empty[ ]
end
subgraph Drive Disabled
    A0["Start (0)"]
    A1["Not Ready to Switch On (1)"]
    A2["Switch On Disabled (2)"]
    A3["Ready to Switch On (3)"]
end
subgraph Drive Active
    A4["Switched On (4)"]
    A5["Operation Enabled (5)"]
    A6["Quick Stop Active (6)"]
end
A0-->|0|A1
A1-->|1|A2
A2-->|2|A3
A3-->|3|A4
A4-->|4|A5
A5-->|5|A4
A4-->|6|A3
A3-->|7|A2
A5-->|8|A3
A5-->|9|A2
A4-->|10|A2
A5-->|11|A6
A6-->|12|A2
empty-->|13|A7
A7-->|14|A8
A8-->|15|A2
A6-->|16|A5
```
 */
struct ControlWord /*: uint16_t*/ {
    /* 0x6040 */
    union {
        unsigned short cw;
        struct {
            unsigned short SwitchOn : 1;
            unsigned short EnableVoltage : 1;
            unsigned short QuickStop : 1;
            unsigned short EnableOperation : 1;
            //unsigned short OperationMode : 3;
            unsigned short OperationMode1 : 1;
            unsigned short OperationMode2 : 1;
            unsigned short OperationMode3 : 1;
            unsigned short FaultReset : 1;
            unsigned short Halt : 1;
            unsigned short OpMode : 1;
            unsigned short /*reserved*/ : 1;
            unsigned short Optional : 5;

        };
    };

public: // Mode Specific Bits
    void OpHalt() {
        Halt = 1;
    }
    void OpUnHalt() {
        Halt = 0;
    }
public: // when home mode
    void OpStartHoming() {
        OperationMode1 = 1;
    }
public: // when Encoder Follow(ef) mode
    void OpRisingEdge() {
        OperationMode1 = 1;
    }
    void OpFollowEncode() {
        OperationMode2 = 0;
    }
    void OpStopFollowingEncode() {
        OperationMode2 = 1;
    }
    void OpUseAccelStop() {
        OperationMode3 = 0;
    }
    void OpStopHard() {
        OperationMode3 = 1;
    }
public: // when Profile Position(pp) mode
    void OpNewSetPoint() {
        OperationMode1 = 1;
    }
    void OpChangeSetFinish() {
        OperationMode2 = 0;
    }
    void OpChangeSetOverride() {
        OperationMode2 = 1;
    }
    void OpAbsolutePostion() {
        OperationMode3 = 0;
    }
    void OpRelativePostion() {
        OperationMode3 = 1;
    }
    void OpChangeSetPoint() {
        OpMode = 1;
    }
    void OpReachSetPointStop() {
        OpMode = 0;
    }

public: // System State Machine

    /**
     * state to "Ready to Switch On"
     */
    void OpShutDown() {
        SwitchOn = 0;
        EnableVoltage = 1;
        QuickStop = 1;
        FaultReset = 0;
    }
    /**
     * state to "Switch On"
     */
    void OpSwitchOn() {
        SwitchOn = 1;
        EnableVoltage = 1;
        QuickStop = 1;
        EnableOperation = 1;
        FaultReset = 1;
    }
    /**
     * state to "Switch On disabled"
     */
    void OpDisableVoltage() {
        EnableVoltage = 0;
        FaultReset = 0;
    }
    /**
     * state to "Switch On disabled"
     * or "Quick Stop Active" when "Operation Enabled"
     */
    void OpQuickStop() {
        EnableVoltage = 1;
        QuickStop = 0;
        FaultReset = 0;
    }
    /**
     * state to "Switch On"
     */
    void OpDisableOperation() {
        SwitchOn = 1;
        EnableVoltage = 1;
        QuickStop = 1;
        EnableOperation = 0;
        FaultReset = 0;
    }
    /**
     * state to "Operation Enabled"
     */
    void OpEnableOperation() {
        SwitchOn = 1;
        EnableVoltage = 1;
        QuickStop = 1;
        EnableOperation = 1;
        FaultReset = 0;
    }
    /**
     * state to "Switch On Disabled" when "Fault"
     * error see 0x605Eh
     */
    void OpFaultReset() {
        FaultReset = 1; // Rising
    }
};
struct StatusWord /*: uint16_t*/ {
    /* 0x6041 */
    union {
        unsigned short sw;
        struct {
            unsigned short ReadyToSwitchOn : 1;
            unsigned short SwitchOn : 1;
            unsigned short OperationEnable : 1;
            unsigned short Fault : 1;
            unsigned short VoltageEnable : 1;
            unsigned short QuickStop : 1;
            unsigned short SwitchOnDisabled : 1;
            unsigned short Warning : 1;
            unsigned short ManufacturerSpecific  : 1;
            unsigned short Remove : 1;
            unsigned short TargetReachecd : 1;
            unsigned short InternalLimitActive : 1;
            unsigned short OperationModeSpecific  : 2;
            unsigned short ManufacturerSpecificHome : 1;
            unsigned short ManufacturerSpecific2 : 1;
        };
    };

public: // when home mode
    bool IsHomingCompleted() {
        return OperationModeSpecific & 0x1;
    }
    bool IsHomingError() {
        return OperationModeSpecific & 0x2;
    }
public: // when Encoder Follow(ef) mode
    bool IsEFSetPointAck() {
        return OperationModeSpecific & 0x1;
    }
public: // when Profile Position(pp) mode
    bool IsPPSetPointAck() {
        return OperationModeSpecific & 0x1;
    }
    bool IsPPFollowingError() {
        return OperationModeSpecific & 0x2;
    }
public: // System State Machine

    bool IsNotReadyToSwitchOn() {
        return ReadyToSwitchOn == 0 && SwitchOn == 0 && OperationEnable ==  0 && Fault == 0 && SwitchOnDisabled == 0;
    }
    bool IsSwitchOnDisabled() {
        return ReadyToSwitchOn == 0 && SwitchOn == 0 && OperationEnable ==  0 && Fault == 0 && SwitchOnDisabled == 1;
    }
    bool IsReadyToSwitchOn() {
        return ReadyToSwitchOn == 1 && SwitchOn == 0 && OperationEnable ==  0 && Fault == 0 && SwitchOnDisabled == 0 && QuickStop == 1;
    }
    bool IsSwichedOn() {
        return ReadyToSwitchOn == 1 && SwitchOn == 1 && OperationEnable ==  0 && Fault == 0 && SwitchOnDisabled == 0 && QuickStop == 1;
    }
    bool IsOperationEnabled() {
        return ReadyToSwitchOn == 1 && SwitchOn == 1 && OperationEnable ==  1 && Fault == 0 && SwitchOnDisabled == 0 && QuickStop == 1;
    }
    bool IsQuichStopActive() {
        return ReadyToSwitchOn == 1 && SwitchOn == 1 && OperationEnable ==  1 && Fault == 0 && SwitchOnDisabled == 0 && QuickStop == 0;
    }
    bool IsFaultReactive() {
        return ReadyToSwitchOn == 1 && SwitchOn == 1 && OperationEnable ==  1 && Fault == 1 && SwitchOnDisabled == 0;
    }
    bool IsFault() {
        return ReadyToSwitchOn == 0 && SwitchOn == 0 && OperationEnable ==  0 && Fault == 1 && SwitchOnDisabled == 0;
    }
};

enum operation_modes {
    // 0x6060 Modes of Operation, i8
    // 0x6061 Modes of Operation Display, i8
    kNone = 0, // nop mode
    kPP = 1,// Profile Position Mode(pp)
    kPV = 3,// Profile Velocity Mode(pv)
    kTQ = 4,// Torque Profile Mode(tq)
    kHome = 6,// Homing Mode
};

#include <inttypes.h>

struct axis {
    // input
    StatusWord status_word; // 0x6041 must
    uint16_t most_recent_error_code; // 0x603f, 0x1001 list of error
    union {int support_mode;
        struct {
            int pp:1; // position profile
            int vi:1; // velocity
            int pv:1; // profile velocity
            int tq:1; // torque mode
            int r:1; // reserved
            int hm:1; // homing
            int ip:1; // interpolated modes
            int /* addition reserved modes */:9;
            int /* manufacturer specific modes*/:16;
        };}; // 0x6502
    operation_modes mode_display; // 0x6061 must

    // output
    ControlWord control_word; // 0x6040 must
    operation_modes mode; // 0x6060 must
    uint32_t postion_limits_array; // 0x607d TODO
    uint32_t maximum_profile_velocity; // 0x607f
    uint32_t profile_velocity; // 0x6081
    uint32_t profile_acceleration; // 0x6083
    uint32_t profile_deceleration; // 0x6084
    uint32_t quick_stop_deceleration; // 0x6085
    uint32_t max_acceleration; // 0x60c5
    uint32_t max_deceleration; // 0x60c6

    int unit;

    // home
    int home_offset; // 0x607c
    int8_t homing_method; // 0x6098
    uint32_t homing_speed_array; // 0x6099 TODO
    uint32_t homing_acceleration; // 0x609a

    // pp mode
    int position_demand_value; // 0x6062
    int position_actual_value; // 0x6063/0x6064 must0x6064
    int new_target_position; // 0x607a must

    // pv mode
    int velocity_demand_value; // 0x606b
    int velocity_actual_value; // 0x606c must
    int target_velocity; // 0x60ff must
};
// 0x605a, quick_stop_option_code
// 0x605b, shutdown_option_code
// 0x605c, disable_operation_option_code
// 0x605d, halt_option_code
// 0x60F2, Position Demand Value
// 0x60F4, Following Error Actual Value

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
