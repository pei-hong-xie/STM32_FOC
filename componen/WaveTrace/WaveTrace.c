#include "WaveTrace.h"

#include <string.h>

#include "../CDCTL/CDCTL.h"
#include "../Current_Sensor/Current_Sensor.h"
#include "../Debug/Debug.h"
#include "../DRV8323RS/DRV8323RS.h"
#include "../PWM/PWM.h"
#include "../TLE5012B/TLE5012B.h"
#include "../TuneControl/TuneControl.h"
#include "../cdnet/core/cdnet_core.h"

#define WAVETRACE_RING_SIZE              256U
#define WAVETRACE_RING_MASK              (WAVETRACE_RING_SIZE - 1U)
#define WAVETRACE_MAX_SAMPLES_PER_PACKET ((CDN_MAX_DAT - sizeof(WaveTrace_DataPacketHeader)) / \
                                          sizeof(WaveTrace_CurrentLoopSample))
#define WAVETRACE_MIN_SAMPLES_PER_PACKET 8U

static WaveTrace_CurrentLoopSample g_ring[WAVETRACE_RING_SIZE];
static volatile uint16_t g_ring_write;
static volatile uint16_t g_ring_read;
static volatile uint16_t g_decim_counter;
static volatile uint16_t g_dropped_samples;
static volatile int16_t g_last_id_target;
static volatile int16_t g_last_iq_target;

static uint16_t g_packet_seq;
static volatile uint16_t g_decimation = WAVETRACE_DEFAULT_DECIMATION;
static volatile uint8_t g_streaming;
static uint8_t g_sock_bound;
static uint8_t g_peer_valid;
static cdn_sockaddr_t g_peer;
static cdn_sock_t g_sock;
static cdn_ns_t *g_ns;
static uint8_t g_log_next_data_packet;

static uint16_t WaveTrace_NextIndex(uint16_t index)
{
    return (uint16_t)((index + 1U) & WAVETRACE_RING_MASK);
}

static int16_t WaveTrace_EncodeS16(float value)
{
    if (value > 32767.0f)
    {
        return 32767;
    }
    if (value < -32768.0f)
    {
        return -32768;
    }
    return (int16_t)(value >= 0.0f ? (value + 0.5f) : (value - 0.5f));
}

static uint16_t WaveTrace_GetBusVoltageCenti(void)
{
    float voltage = Current_Sensor_GetBusVoltage();
    if (voltage <= 0.0f)
    {
        return 0U;
    }

    float scaled = voltage * 100.0f;
    if (scaled >= 65535.0f)
    {
        return 65535U;
    }
    return (uint16_t)(scaled + 0.5f);
}

static uint16_t WaveTrace_GetLoopHz(void)
{
    uint32_t period = Get_Auto_Reload_Registers();
    if (period == 0U)
    {
        period = 1U;
    }

    uint32_t hz = 170000000U / (period * 2U);
    if (hz > 65535U)
    {
        hz = 65535U;
    }
    return (uint16_t)hz;
}

static uint32_t WaveTrace_GetLateCount(void)
{
    return TLE5012B_GetDmaLateCount();
}

static uint8_t WaveTrace_GetFaultActive(void)
{
    return DRV8323RS_FaultActive() ? 1U : 0U;
}

static uint16_t WaveTrace_GetQueuedCount(void)
{
    return (uint16_t)((g_ring_write - g_ring_read) & WAVETRACE_RING_MASK);
}

static void WaveTrace_ResetQueue(void)
{
    g_ring_write = 0U;
    g_ring_read = 0U;
    g_decim_counter = 0U;
}

static uint8_t WaveTrace_GetFlags(void)
{
    uint8_t flags = 0U;

    if (g_streaming != 0U)
    {
        flags |= WAVETRACE_FLAG_STREAMING;
    }
    if (g_dropped_samples != 0U)
    {
        flags |= WAVETRACE_FLAG_DROPPED;
    }
    return flags;
}

static void WaveTrace_SendStatus(cdn_pkt_t *pkt)
{
    if (pkt == NULL)
    {
        return;
    }

    pkt->dst = pkt->src;
    cdn_pkt_prepare(&g_sock, pkt);

    WaveTrace_StatusPacket status = {
        .type = WAVETRACE_PKT_STATUS,
        .flags = WaveTrace_GetFlags(),
        .dropped_samples = g_dropped_samples,
        .queued_samples = WaveTrace_GetQueuedCount(),
        .loop_hz = WaveTrace_GetLoopHz(),
        .decimation = g_decimation,
        .bus_voltage_centi = WaveTrace_GetBusVoltageCenti(),
        .late_count = WaveTrace_GetLateCount(),
        .fault_active = WaveTrace_GetFaultActive(),
        .reserved = 0U
    };

    memcpy(pkt->dat, &status, sizeof(status));
    pkt->len = (uint8_t)sizeof(status);
    Debug("wt: tx status flags=0x%02X q=%u dropped=%u loop=%u decim=%u bus=%u late=%lu fault=%u peer=%02X:%u\r\n",
          status.flags,
          status.queued_samples,
          status.dropped_samples,
          status.loop_hz,
          status.decimation,
          status.bus_voltage_centi,
          (unsigned long)status.late_count,
          status.fault_active,
          pkt->dst.addr[2],
          pkt->dst.port);
    cdn_sock_sendto(&g_sock, pkt);
}

static void WaveTrace_ProcessCommand(cdn_pkt_t *pkt)
{
    if (pkt == NULL)
    {
        return;
    }

    if (pkt->len == 0U)
    {
        WaveTrace_SendStatus(pkt);
        return;
    }

    g_peer = pkt->src;
    g_peer_valid = 1U;

    switch (pkt->dat[0])
    {
    case WAVETRACE_CMD_START:
    {
        uint16_t cmd_decimation = g_decimation;
        if (pkt->len >= sizeof(WaveTrace_CommandPacket))
        {
            const WaveTrace_CommandPacket *cmd = (const WaveTrace_CommandPacket *)pkt->dat;
            WaveTrace_SetDecimation(cmd->decimation);
            cmd_decimation = cmd->decimation;
        }
        WaveTrace_ResetQueue();
        g_dropped_samples = 0U;
        g_packet_seq = 0U;
        g_streaming = 1U;
        g_log_next_data_packet = 1U;
        Debug("wt: rx start src=%02X:%u decim=%u len=%u\r\n",
              pkt->src.addr[2],
              pkt->src.port,
              cmd_decimation,
              pkt->len);
        WaveTrace_SendStatus(pkt);
        break;
    }
    case WAVETRACE_CMD_STOP:
        g_streaming = 0U;
        WaveTrace_ResetQueue();
        Debug("wt: rx stop src=%02X:%u\r\n", pkt->src.addr[2], pkt->src.port);
        WaveTrace_SendStatus(pkt);
        break;
    case WAVETRACE_CMD_STATUS:
        Debug("wt: rx status src=%02X:%u\r\n", pkt->src.addr[2], pkt->src.port);
        WaveTrace_SendStatus(pkt);
        break;
    default:
        Debug("wt: rx unknown cmd=0x%02X src=%02X:%u len=%u\r\n",
              pkt->dat[0],
              pkt->src.addr[2],
              pkt->src.port,
              pkt->len);
        cdn_pkt_free(g_ns, pkt);
        break;
    }
}

static void WaveTrace_ProcessRx(void)
{
    cdn_pkt_t *pkt;

    while ((pkt = cdn_sock_recvfrom(&g_sock)) != NULL)
    {
        WaveTrace_ProcessCommand(pkt);
    }
}

static void WaveTrace_SendData(void)
{
    if (g_ns == NULL || g_sock_bound == 0U || g_streaming == 0U || g_peer_valid == 0U)
    {
        return;
    }

    if (TuneControl_TxPriorityActive() != 0U)
    {
        return;
    }

    if (WaveTrace_GetQueuedCount() == 0U)
    {
        return;
    }

    if (WaveTrace_GetQueuedCount() < WAVETRACE_MIN_SAMPLES_PER_PACKET)
    {
        return;
    }

    cdn_pkt_t *pkt = cdn_pkt_alloc(g_ns);
    if (pkt == NULL)
    {
        return;
    }

    pkt->dst = g_peer;
    cdn_pkt_prepare(&g_sock, pkt);

    WaveTrace_DataPacketHeader header = {
        .type = WAVETRACE_PKT_DATA,
        .flags = WaveTrace_GetFlags(),
        .seq = g_packet_seq++,
        .dropped_samples = g_dropped_samples,
        .loop_hz = WaveTrace_GetLoopHz(),
        .decimation = g_decimation,
        .id_target = g_last_id_target,
        .iq_target = g_last_iq_target,
        .bus_voltage_centi = WaveTrace_GetBusVoltageCenti(),
        .late_count = WaveTrace_GetLateCount(),
        .fault_active = WaveTrace_GetFaultActive(),
        .sample_count = 0U,
        .sample_size = (uint8_t)sizeof(WaveTrace_CurrentLoopSample),
        .reserved = 0U
    };

    uint8_t count = 0U;
    uint8_t *out = pkt->dat + sizeof(header);
    while (count < WAVETRACE_MAX_SAMPLES_PER_PACKET && g_ring_read != g_ring_write)
    {
        const WaveTrace_CurrentLoopSample *sample = &g_ring[g_ring_read];
        memcpy(out, sample, sizeof(*sample));
        out += sizeof(*sample);
        g_ring_read = WaveTrace_NextIndex(g_ring_read);
        count++;
    }

    if (count == 0U)
    {
        cdn_pkt_free(g_ns, pkt);
        return;
    }

    header.sample_count = count;
    memcpy(pkt->dat, &header, sizeof(header));
    pkt->len = (uint8_t)(sizeof(header) + (count * sizeof(WaveTrace_CurrentLoopSample)));
    if (g_log_next_data_packet != 0U)
    {
        Debug("wt: tx data seq=%u count=%u q_rem=%u dropped=%u id_t=%d iq_t=%d late=%lu fault=%u peer=%02X:%u\r\n",
              header.seq,
              header.sample_count,
              WaveTrace_GetQueuedCount(),
              header.dropped_samples,
              header.id_target,
              header.iq_target,
              (unsigned long)header.late_count,
              header.fault_active,
              pkt->dst.addr[2],
              pkt->dst.port);
        g_log_next_data_packet = 0U;
    }
    cdn_sock_sendto(&g_sock, pkt);
}

void WaveTrace_Init(void)
{
    memset(&g_sock, 0, sizeof(g_sock));
    memset(&g_peer, 0, sizeof(g_peer));
    WaveTrace_ResetQueue();
    g_dropped_samples = 0U;
    g_last_id_target = 0;
    g_last_iq_target = 0;
    g_packet_seq = 0U;
    g_streaming = 0U;
    g_peer_valid = 0U;
    g_decimation = WAVETRACE_DEFAULT_DECIMATION;
    g_log_next_data_packet = 0U;

    g_ns = CDCTL_GetNamespace();
    if (g_ns == NULL)
    {
        g_sock_bound = 0U;
        Debug("wt: init failed, namespace null\r\n");
        return;
    }

    g_sock.port = WAVETRACE_PORT;
    g_sock.ns = g_ns;
    g_sock_bound = (cdn_sock_bind(&g_sock) == 0) ? 1U : 0U;
    Debug("wt: init ns=%p bind=%u port=%u decim=%u\r\n",
          (void *)g_ns,
          g_sock_bound,
          g_sock.port,
          g_decimation);
}

void WaveTrace_Service(void)
{
    if (g_sock_bound == 0U)
    {
        return;
    }

    WaveTrace_ProcessRx();
    WaveTrace_SendData();
}

void WaveTrace_Enable(uint8_t enable)
{
    g_streaming = (enable != 0U) ? 1U : 0U;
    if (g_streaming == 0U)
    {
        WaveTrace_ResetQueue();
    }
}

void WaveTrace_SetDecimation(uint16_t decimation)
{
    g_decimation = (decimation == 0U) ? 1U : decimation;
}

uint8_t WaveTrace_IsStreaming(void)
{
    return (g_streaming != 0U && g_peer_valid != 0U) ? 1U : 0U;
}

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
                                      float vc)
{
    if (WaveTrace_IsStreaming() == 0U)
    {
        return;
    }

    uint16_t decimation = g_decimation;
    if (decimation == 0U)
    {
        decimation = 1U;
    }

    g_decim_counter++;
    if (g_decim_counter < decimation)
    {
        return;
    }
    g_decim_counter = 0U;

    uint16_t write_index = g_ring_write;
    uint16_t next_index = WaveTrace_NextIndex(write_index);
    if (next_index == g_ring_read)
    {
        g_dropped_samples++;
        return;
    }

    g_last_id_target = WaveTrace_EncodeS16(id_target);
    g_last_iq_target = WaveTrace_EncodeS16(iq_target);

    WaveTrace_CurrentLoopSample sample = {
        .ia = ia,
        .ib = ib,
        .ic = ic,
        .speed_target_rpm = WaveTrace_EncodeS16(speed_target_rpm),
        .speed_meas_rpm = WaveTrace_EncodeS16(speed_meas_rpm),
        .speed_iq_ref = WaveTrace_EncodeS16(speed_iq_ref),
        .id = WaveTrace_EncodeS16(id),
        .iq = WaveTrace_EncodeS16(iq),
        .va = WaveTrace_EncodeS16(va),
        .vb = WaveTrace_EncodeS16(vb),
        .vc = WaveTrace_EncodeS16(vc),
        .angle_raw = angle_raw,
        .angle_elec = angle_elec
    };

    g_ring[write_index] = sample;
    g_ring_write = next_index;
}
