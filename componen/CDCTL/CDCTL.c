#include "CDCTL.h"

#include <string.h>

#include "../Debug/Debug.h"
#include "../cdnet/core/cdnet_core.h"
#include "../cdnet/utils/cd_debug.h"
#include "../cdnet/dev/cdctl_it.h"


static gpio_t cd_int = { .group = CD_INT_GPIO_Port, .num = CD_INT_Pin };
static gpio_t cd_cs = { .group = CD_CS_GPIO_Port, .num = CD_CS_Pin };

static spi_t cd_spi = {
    .spi = SPI2,
    .ns_pin = &cd_cs,
    .dma_rx = DMA2,
    .dma_ch_rx = DMA2_Channel1,
    .dma_ch_tx = DMA2_Channel2,
    .dma_mask = (2 << 0)
};

static cd_frame_t frame_alloc[CDCTL_FRAME_MAX];
static list_head_t frame_free_head = {0};

static cdn_pkt_t packet_alloc[CDCTL_PACKET_MAX];
static list_head_t packet_free_head = {0};

static cdctl_dev_t cdctl_dev = {0};
static cdn_ns_t cdn_ns = {0};
static cdctl_cfg_t cdctl_cfg = CDCTL_CFG_DFT(CDCTL_DEFAULT_MAC);

static cdn_sock_t sock_info = {0};

static void cdctl_service_routine(void)
{
    cdn_pkt_t *pkt;

    while ((pkt = cdn_sock_recvfrom(&sock_info)) != NULL) {
        Debug("cdctl: info req src=%02X:%u len=%u\r\n",
              pkt->src.addr[2],
              pkt->src.port,
              pkt->len);
        pkt->dst = pkt->src;
        cdn_pkt_prepare(&sock_info, pkt);

        if (pkt->len == 0) {
            const char *info = CDCTL_DEVICE_INFO;
            size_t len = strlen(info);
            if (len > CDN_MAX_DAT)
                len = CDN_MAX_DAT;
            memcpy(pkt->dat, info, len);
            pkt->len = (uint8_t)len;
            cdn_sock_sendto(&sock_info, pkt);
        } else {
            cdn_pkt_free(&cdn_ns, pkt);
        }
    }
}


void CDCTL_Init(void)
{
    int dev_ret;
    int intf_ret;
    int sock_ret;

    list_head_init(&frame_free_head);
    list_head_init(&packet_free_head);

    cdn_init_ns(&cdn_ns, &packet_free_head, &frame_free_head);

    for (int i = 0; i < CDCTL_FRAME_MAX; i++)
        cd_list_put(&frame_free_head, &frame_alloc[i]);
    for (int i = 0; i < CDCTL_PACKET_MAX; i++)
        cdn_list_put(&packet_free_head, &packet_alloc[i]);

    spi_wr_init(&cd_spi);
    Debug("cdctl: init start, mac=0x%02X baud=%lu/%lu spi=SPI2\r\n",
          cdctl_cfg.mac,
          (unsigned long)cdctl_cfg.baud_l,
          (unsigned long)cdctl_cfg.baud_h);
    dev_ret = cdctl_dev_init(&cdctl_dev, &frame_free_head, &cdctl_cfg, &cd_spi, &cd_int, EXTI9_5_IRQn);
    Debug("cdctl: dev init ret=%d baud_now=%lu/%lu\r\n",
          dev_ret,
          (unsigned long)cdctl_cfg.baud_l,
          (unsigned long)cdctl_cfg.baud_h);

    intf_ret = cdn_add_intf(&cdn_ns, &cdctl_dev.cd_dev, 0, cdctl_cfg.mac);
    Debug("cdctl: add intf ret=%d net=0 mac=0x%02X\r\n", intf_ret, cdctl_cfg.mac);

    sock_info.port = 1;
    sock_info.ns = &cdn_ns;
    sock_ret = cdn_sock_bind(&sock_info);
    Debug("cdctl: info sock bind ret=%d port=%u\r\n", sock_ret, sock_info.port);

    d_info("cdctl: init, mac %u\n", cdctl_cfg.mac);
}

void CDCTL_Routine(void)
{
    cdn_routine(&cdn_ns);
    cdctl_service_routine();
}

void CDCTL_EXTI_IRQHandler(void)
{
    __HAL_GPIO_EXTI_CLEAR_IT(CD_INT_Pin);
    cdctl_int_isr(&cdctl_dev);
}

void CDCTL_DMA_RX_IRQHandler(void)
{
    cd_spi.dma_rx->IFCR = cd_spi.dma_mask;
    cdctl_spi_isr(&cdctl_dev);
}

cdn_ns_t *CDCTL_GetNamespace(void)
{
    return &cdn_ns;
}
