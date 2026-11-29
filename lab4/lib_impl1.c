#include <math.h>
#include <stddef.h>
#include "contracts.h"

float sin_integral(float a, float b, float e) {
    if (e <= 0.0f || b <= a) {
        return 0.0f;
    }

    float sum = 0.0f;
    float x = a;

    while (x < b) {
        float h = e;
        if (x + h > b) {
            h = b - x;
        }
        sum += sinf(x) * h;
        x += h;
    }

    return sum;
}

int *sort(int *array, size_t n) {
    for (size_t i = 0; i + 1 < n; i++) {
        for (size_t j = 0; j + 1 < n - i; j++) {
            if (array[j] > array[j + 1]) {
                int tmp = array[j];
                array[j] = array[j + 1];
                array[j + 1] = tmp;
            }
        }
    }
    return array;
}