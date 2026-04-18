#ifndef FOC_H
#define FOC_H

#include <stdint.h>
#include <stddef.h>

typedef struct
{
    float alpha;
    float beta;
} FOC_AlphaBeta;

typedef struct
{
    float d;
    float q;
} FOC_DQ;

typedef struct
{
    float a;
    float b;
    float c;
} FOC_ABC;

// Clarke: (i_a, i_b) -> (i_alpha, i_beta)
void FOC_Clarke(float i_a, float i_b, FOC_AlphaBeta *out);
// Park: (alpha, beta) -> (d, q)
void FOC_Park(const FOC_AlphaBeta *in, float sin_theta, float cos_theta, FOC_DQ *out);
// Inverse Park: (d, q) -> (alpha, beta)
void FOC_InvPark(const FOC_DQ *in, float sin_theta, float cos_theta, FOC_AlphaBeta *out);
// SVPWM: (alpha, beta) -> (a, b, c), with vector limit
void FOC_Svpwm(const FOC_AlphaBeta *in, float limit, FOC_ABC *out);

#endif /* FOC_H */
