#ifndef DRV8323RS_H
#define DRV8323RS_H

#include <stdbool.h>
#include <stdint.h>

void DRV8323RS_Init(void);
uint16_t DRV8323RS_ReadReg(uint8_t addr);
void DRV8323RS_WriteReg(uint8_t addr, uint16_t data);
bool DRV8323RS_FaultActive(void);
void DRV8323RS_SetEnable(bool enable);

#endif /* DRV8323RS_H */
