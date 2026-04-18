#ifndef TUNECONTROL_H
#define TUNECONTROL_H

#include <stdint.h>

#define TUNECTL_PORT                        3U
#define TUNECTL_MIN_APPLY_INTERVAL_MS       200U

#define TUNECTL_CMD_GET_STATE               0x01U
#define TUNECTL_CMD_SET_SPEED_PID           0x02U
#define TUNECTL_CMD_SET_SPEED_CFG           0x03U
#define TUNECTL_CMD_ROLLBACK                0x04U
#define TUNECTL_CMD_RESTORE_DEFAULT         0x05U

#define TUNECTL_PKT_STATE                   0x81U

#define TUNECTL_STATUS_OK                   0x00U
#define TUNECTL_STATUS_RATE_LIMIT           0x01U
#define TUNECTL_STATUS_FAULT_LOCKED         0x02U
#define TUNECTL_STATUS_INVALID              0x03U
#define TUNECTL_STATUS_APPLIED_CLAMPED      0x04U

#define TUNECTL_FLAG_SPEED_ENABLED          (1U << 0)
#define TUNECTL_FLAG_FAULT_ACTIVE           (1U << 1)

#define TUNECTL_CFG_APPLY_MODE              (1U << 0)
#define TUNECTL_CFG_APPLY_TARGET_RPM        (1U << 1)
#define TUNECTL_CFG_APPLY_ACCEL_RPM_S       (1U << 2)
#define TUNECTL_CFG_APPLY_IQ_LIMIT          (1U << 3)

typedef struct __attribute__((packed))
{
    uint8_t cmd;
    uint8_t reserved;
    float kp;
    float ki;
    float kd;
} TuneControl_SetSpeedPidPacket;

typedef struct __attribute__((packed))
{
    uint8_t cmd;
    uint8_t mode;
    uint16_t apply_mask;
    float target_rpm;
    float accel_rpm_s;
    float iq_limit;
} TuneControl_SetSpeedCfgPacket;

typedef struct __attribute__((packed))
{
    uint8_t type;
    uint8_t status;
    uint8_t mode;
    uint8_t flags;
    uint8_t last_cmd;
    uint16_t apply_seq;
    uint8_t reserved;
    float speed_kp;
    float speed_ki;
    float speed_kd;
    float speed_iq_limit;
    float speed_target_rpm_cmd;
    float speed_target_rpm;
    float speed_accel_rpm_s;
    float speed_measured_rpm;
    float speed_iq_ref;
    float id_target;
    float iq_target;
    float id_meas;
    float iq_meas;
    float bus_voltage;
} TuneControl_StatePacket;

void TuneControl_Init(void);
void TuneControl_Service(void);
uint8_t TuneControl_TxPriorityActive(void);

#endif /* TUNECONTROL_H */
