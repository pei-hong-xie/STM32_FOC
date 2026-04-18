#include "FOC.h"

#include <math.h>

#define FOC_SQRT3 1.732050808f
#define FOC_INV_SQRT3 0.577350269f

static float FOC_Clamp(float val, float min_val, float max_val)
{
    if (val > max_val)
    {
        return max_val;
    }
    if (val < min_val)
    {
        return min_val;
    }
    return val;
}

void FOC_Clarke(float i_a, float i_b, FOC_AlphaBeta *out)
{
    if (out == NULL)
    {
        return;
    }
    out->alpha = i_a;
    out->beta = (i_a + 2.0f * i_b) * FOC_INV_SQRT3;
}

void FOC_Park(const FOC_AlphaBeta *in, float sin_theta, float cos_theta, FOC_DQ *out)
{
    if (in == NULL || out == NULL)
    {
        return;
    }
    out->d = in->alpha * cos_theta + in->beta * sin_theta;
    out->q = -in->alpha * sin_theta + in->beta * cos_theta;
}

void FOC_InvPark(const FOC_DQ *in, float sin_theta, float cos_theta, FOC_AlphaBeta *out)
{
    if (in == NULL || out == NULL)
    {
        return;
    }
    out->alpha = in->d * cos_theta - in->q * sin_theta;
    out->beta = in->d * sin_theta + in->q * cos_theta;
}

void FOC_Svpwm(const FOC_AlphaBeta *in, float limit, FOC_ABC *out)
{
    if (in == NULL || out == NULL)
    {
        return;
    }

    if (limit > 0.0f)
    {
        float norm = sqrtf(in->alpha * in->alpha + in->beta * in->beta);
        if (norm > limit)
        {
            float scale = limit / norm;
            out->a = in->alpha * scale;
            out->b = in->beta * scale;
        }
        else
        {
            out->a = in->alpha;
            out->b = in->beta;
        }
    }
    else
    {
        out->a = in->alpha;
        out->b = in->beta;
    }

    float v_a = out->a;
    float v_b = -0.5f * out->a + 0.866025404f * out->b;
    float v_c = -v_a - v_b;

    float v_max = v_a;
    if (v_b > v_max)
    {
        v_max = v_b;
    }
    if (v_c > v_max)
    {
        v_max = v_c;
    }
    float v_min = v_a;
    if (v_b < v_min)
    {
        v_min = v_b;
    }
    if (v_c < v_min)
    {
        v_min = v_c;
    }
    float v_offset = -0.5f * (v_max + v_min);
    v_a += v_offset;
    v_b += v_offset;
    v_c += v_offset;

    if (limit > 0.0f)
    {
        v_a = FOC_Clamp(v_a, -limit, limit);
        v_b = FOC_Clamp(v_b, -limit, limit);
        v_c = FOC_Clamp(v_c, -limit, limit);
    }

    out->a = v_a;
    out->b = v_b;
    out->c = v_c;
}
