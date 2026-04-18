#include "DRV8323RS.h"
#include "spi.h"
#include "../Debug/Debug.h"

uint16_t DRV8323RS_ReadReg(uint8_t addr)
{
  uint16_t rx_val = 0;
  uint16_t val = 0x8000U | ((uint16_t)addr << 11);

  HAL_GPIO_WritePin(DRV_CS_GPIO_Port, DRV_CS_Pin, GPIO_PIN_RESET);
  (void)HAL_SPI_TransmitReceive(&hspi3, (uint8_t *)&val, (uint8_t *)&rx_val, 1, HAL_MAX_DELAY);
  HAL_GPIO_WritePin(DRV_CS_GPIO_Port, DRV_CS_Pin, GPIO_PIN_SET);

  return rx_val;
}

void DRV8323RS_WriteReg(uint8_t addr, uint16_t data)
{
  uint16_t val = ((uint16_t)addr << 11) | data;

  HAL_GPIO_WritePin(DRV_CS_GPIO_Port, DRV_CS_Pin, GPIO_PIN_RESET);
  (void)HAL_SPI_Transmit(&hspi3, (uint8_t *)&val, 1, HAL_MAX_DELAY);
  HAL_GPIO_WritePin(DRV_CS_GPIO_Port, DRV_CS_Pin, GPIO_PIN_SET);
}

bool DRV8323RS_FaultActive(void)
{
  return (HAL_GPIO_ReadPin(DRV_FAULT_GPIO_Port, DRV_FAULT_Pin) == GPIO_PIN_RESET);
}

void DRV8323RS_SetEnable(bool enable)
{
  HAL_GPIO_WritePin(DRV_EN_GPIO_Port, DRV_EN_Pin, enable ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void DRV8323RS_Init(void)
{
  HAL_GPIO_WritePin(DRV_CS_GPIO_Port, DRV_CS_Pin, GPIO_PIN_SET);
  DRV8323RS_SetEnable(true);

  Debug("drv 05: %04x\n", DRV8323RS_ReadReg(0x05));
  Debug("drv 03: %04x\n", DRV8323RS_ReadReg(0x03));
  Debug("drv 04: %04x\n", DRV8323RS_ReadReg(0x04));
  DRV8323RS_WriteReg(0x03, 0x0388);
  DRV8323RS_WriteReg(0x04, 0x0788);
  Debug("drv 03: %04x\n", DRV8323RS_ReadReg(0x03));
  Debug("drv 04: %04x\n", DRV8323RS_ReadReg(0x04));

  Debug("drv 02: %04x\n", DRV8323RS_ReadReg(0x02));
  DRV8323RS_WriteReg(0x02, 0x1 << 2);
  Debug("drv 02: %04x\n", DRV8323RS_ReadReg(0x02));

  HAL_Delay(5);
  Debug("drv 06: %04x\n", DRV8323RS_ReadReg(0x06));
  DRV8323RS_WriteReg(0x06, 0x0283 | (7 << 2));
  Debug("drv 06: %04x\n", DRV8323RS_ReadReg(0x06));
  HAL_Delay(5);
  DRV8323RS_WriteReg(0x06, 0x0283);
  Debug("drv 06: %04x\n", DRV8323RS_ReadReg(0x06));
  DRV8323RS_WriteReg(0x02, (1 << 7) | (1 << 5)); // otw err, 3x pwm mode
}
