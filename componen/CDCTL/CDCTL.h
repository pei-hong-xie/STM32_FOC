#ifndef __CDCTL_APP_H__
#define __CDCTL_APP_H__

#include <stdint.h>
#include <stdbool.h>

#include "../cdnet/core/cdnet_core.h"

#ifndef CDCTL_DEFAULT_MAC
#define CDCTL_DEFAULT_MAC 0xfe
#endif

#ifndef CDCTL_DEFAULT_BAUD
#define CDCTL_DEFAULT_BAUD 115200U
#endif

#ifndef CDCTL_FRAME_MAX
#define CDCTL_FRAME_MAX 60
#endif

#ifndef CDCTL_PACKET_MAX
#define CDCTL_PACKET_MAX 60
#endif

#ifndef CDCTL_DEVICE_INFO
#define CDCTL_DEVICE_INFO "M: FOC; S: 0000; SW: 0.1"
#endif

void CDCTL_Init(void);
void CDCTL_Routine(void);
void CDCTL_EXTI_IRQHandler(void);
void CDCTL_DMA_RX_IRQHandler(void);
cdn_ns_t *CDCTL_GetNamespace(void);

#endif
