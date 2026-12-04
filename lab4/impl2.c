#include <math.h>
#include "contracts.h"

float sin_integral(float a, float b, float e) {
    if (e <= 0.0f) {
        return 0.0f;
    }

    float sum = 0.0f;
    float x = a;

    while (x < b) {
        float next = x + e;

        if (e < 1e-6f) {
            break;
        }

        if (next > b) {
            next = b;
        }

        sum += 0.5f * (sinf(x) + sinf(next)) * (next - x);
        x += e;
    }

    return sum;
}

float e(int x) {
    float sum = 1.0f;
    float fact = 1.0f;

    for (int i = 1; i <= x; i++) {
        fact *= (float)i;
        sum += 1.0f / fact;
    }

    return sum;
}