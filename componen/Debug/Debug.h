#ifndef DEBUG_H
#define DEBUG_H

#include <stdint.h>

void Debug(const char *fmt, ...);
void Debug_VofaCurrents(int16_t ia, int16_t ib, int16_t ic);
void Debug_AbcCurrents(int16_t ia, int16_t ib, int16_t ic);
void Debug_AbcVoltages(float va, float vb, float vc);

#endif /* DEBUG_H */
