#ifndef TLE5012B_H
#define TLE5012B_H

#include <stdint.h>

#define SEN_CS_Pin GPIO_PIN_4
#define SEN_CS_GPIO_Port GPIOA
#define TLE5012B_USE_DMA_SAMPLING 0U

void TLE5012B_Init(void);
void TLE5012B_PrepareDma(void);
uint16_t TLE5012B_ReadReg(uint8_t addr);
void TLE5012B_WriteReg(uint8_t addr, uint16_t value);
uint16_t TLE5012B_ReadAngleRaw(void);
uint16_t TLE5012B_ReadAngleRawBlocking(void);
void TLE5012B_RecordDmaLate(uint16_t used_raw, uint16_t observed_raw);
void TLE5012B_UpdateSpeed(uint16_t angle_raw);
uint16_t TLE5012B_GetAngleFiltered(void);
int32_t TLE5012B_GetSpeed(void);
float TLE5012B_GetSpeedRpm(void);
uint32_t TLE5012B_GetDmaLateCount(void);
uint16_t TLE5012B_GetDmaLateUsedRaw(void);
uint16_t TLE5012B_GetDmaLateObservedRaw(void);

#endif /* TLE5012B_H */
