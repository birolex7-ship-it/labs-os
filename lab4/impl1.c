#include <math.h>
#include "contracts.h"

float sin_integral(float a, float b, float e) {
    if (e <= 0.0f) {
        return 0.0f;
    }

    float sum = 0.0f;
    float x = a;

    while (x < b) {
        float step = e;

        if (e < 1e-6f) {
            break;
        }

        if (x + step > b) {
            step = b - x;
        }

        sum += sinf(x) * step;
        x += e;
    }

    return sum;
}

float e(int x) {
    if (x == 0) {
        return 1.0f;
    }

    float base = 1.0f + 1.0f / (float)x;

    return powf(base, (float)x);
}
