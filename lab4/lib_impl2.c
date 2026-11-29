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
        sum += (sinf(x) + sinf(x + h)) / 2.0f * h;
        x += h;
    }

    return sum;
}

static void quick_sort(int *a, int lo, int hi) {
    if (lo >= hi) {
        return;
    }

    int pivot = a[(lo + hi) / 2];
    int i = lo;
    int j = hi;

    while (i <= j) {
        while (a[i] < pivot) {
            i++;
        }
        while (a[j] > pivot) {
            j--;
        }
        if (i <= j) {
            int tmp = a[i];
            a[i] = a[j];
            a[j] = tmp;
            i++;
            j--;
        }
    }

    quick_sort(a, lo, j);
    quick_sort(a, i, hi);
}

int *sort(int *array, size_t n) {
    if (n > 1) {
        quick_sort(array, 0, (int)n - 1);
    }
    return array;
}