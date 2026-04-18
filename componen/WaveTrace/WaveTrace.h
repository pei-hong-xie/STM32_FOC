#ifndef WAVETRACE_H
#define WAVETRACE_H

#include <stdint.h>

#define WAVETRACE_PORT                   2U
#define WAVETRACE_DEFAULT_DECIMATION     64U

#define WAVETRACE_CMD_START              0x01U
#define WAVETRACE_CMD_STOP               0x02U
#define WAVETRACE_CMD_STATUS             0x03U

#define WAVETRACE_PKT_DATA               0x81U
#define WAVETRACE_PKT_STATUS             0x82U

#define WAVETRACE_FLAG_STREAMING         (1U << 0)
#define WAVETRACE_FLAG_DROPPED           (1U << 1)

typedef struct __attribute__((packed))
{
    uint8_t cmd;
    uint8_t reserved;
    uint16_t decimation;
} WaveTrace_CommandPacket;

typedef struct __attribute__((packed))
{
    uint8_t type;
    uint8_t flags;
    uint16_t dropped_samples;
    uint16_t queued_samples;
    uint16_t loop_hz;
    uint16_t decimation;
    uint16_t bus_voltage_centi;
    uint32_t late_count;
    uint8_t fault_active;
    uint8_t reserved;
} WaveTrace_StatusPacket;

typedef struct __attribute__((packed))
{
    int16_t ia;
    int16_t ib;
    int16_t ic;
    int16_t id;
    int16_t iq;
    int16_t va;
    int16_t vb;
    int16_t vc;
    int16_t speed_target_rpm;
    int16_t speed_meas_rpm;
    int16_t speed_iq_ref;
    uint16_t angle_raw;
    uint16_t angle_elec;
} WaveTrace_CurrentLoopSample;

typedef struct __attribute__((packed))
{
    uint8_t type;
    uint8_t flags;
    uint16_t seq;
    uint16_t dropped_samples;
    uint16_t loop_hz;
    uint16_t decimation;
    int16_t id_target;
    int16_t iq_target;
    uint16_t bus_voltage_centi;
    uint32_t late_count;
    uint8_t fault_active;
    uint8_t sample_count;
    uint8_t sample_size;
    uint8_t reserved;
} WaveTrace_DataPacketHeader;

void WaveTrace_Init(void);
void WaveTrace_Service(void);
void WaveTrace_Enable(uint8_t enable);
void WaveTrace_SetDecimation(uint16_t decimation);
uint8_t WaveTrace_IsStreaming(void);
void WaveTrace_PushCurrentLoopFromIsr(uint16_t angle_raw,
                                      uint16_t angle_elec,
                                      float id_target,
                                      float iq_target,
                                      int16_t ia,
                                      int16_t ib,
                                      int16_t ic,
                                      float speed_target_rpm,
                                      float speed_meas_rpm,
                                      float speed_iq_ref,
                                      float id,
                                      float iq,
                                      float va,
                                      float vb,
                                      float vc);

#endif /* WAVETRACE_H */
