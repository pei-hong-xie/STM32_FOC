#include "Debug.h"
#include "../Current_Sensor/Current_Sensor.h"
#include "usart.h"
#include <stdarg.h>
#include <stdio.h>

__weak void Debug(const char *fmt, ...)
{
  char buffer[512];
  va_list args;
  int length;

  va_start(args, fmt);
  length = vsnprintf(buffer, sizeof(buffer), fmt, args);
  va_end(args);

  if (length <= 0)
  {
    return;
  }

  if (length >= (int)sizeof(buffer))
  {
    length = (int)sizeof(buffer) - 1;
  }

  (void)HAL_UART_Transmit(&huart3, (uint8_t *)buffer, (uint16_t)length, HAL_MAX_DELAY);
}

void Debug_VofaCurrents(int16_t ia, int16_t ib, int16_t ic)
{
  float id = 0.0f;
  float iq = 0.0f;
  char buffer[96];
  (void)ia;
  (void)ib;
  (void)ic;
  Current_Sensor_GetDQCurrent(&id, &iq);
  int length = snprintf(buffer, sizeof(buffer), "dq:%.3f,%.3f\n", id, iq);
  if (length <= 0)
  {
    return;
  }
  if (length >= (int)sizeof(buffer))
  {
    length = (int)sizeof(buffer) - 1;
  }
  (void)HAL_UART_Transmit(&huart3, (uint8_t *)buffer, (uint16_t)length, HAL_MAX_DELAY);
}

void Debug_AbcCurrents(int16_t ia, int16_t ib, int16_t ic)
{
  char buffer[96];
  int length = snprintf(buffer, sizeof(buffer), "abc:%d,%d,%d\n", ia, ib, ic);
  if (length <= 0)
  {
    return;
  }
  if (length >= (int)sizeof(buffer))
  {
    length = (int)sizeof(buffer) - 1;
  }
  (void)HAL_UART_Transmit(&huart3, (uint8_t *)buffer, (uint16_t)length, HAL_MAX_DELAY);
}

void Debug_AbcVoltages(float va, float vb, float vc)
{
  char buffer[96];
  int length = snprintf(buffer, sizeof(buffer), "vabc:%.3f,%.3f,%.3f,", va, vb, vc);
  if (length <= 0)
  {
    return;
  }
  if (length >= (int)sizeof(buffer))
  {
    length = (int)sizeof(buffer) - 1;
  }
  (void)HAL_UART_Transmit(&huart3, (uint8_t *)buffer, (uint16_t)length, HAL_MAX_DELAY);
}
