/*
 * Software License Agreement (MIT License)
 *
 * Copyright (c) 2017, DUKELEC, Inc.
 * All rights reserved.
 *
 * Author: Duke Fong <d@d-l.io>
 */

#ifndef __CD_CONFIG_H__
#define __CD_CONFIG_H__

#define CDCTL_OSC_CLK       12000000UL // 12MHz

#define CD_ARCH_SPI_DMA

#define CD_DEBUG
#define CD_VERBOSE

#define CD_LIST_IT
#define CD_IRQ_SAFE
#define CDN_IRQ_SAFE

#include "main.h"
#include "debug_config.h"

#endif
