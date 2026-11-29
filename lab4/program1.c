#include <stdio.h>
#include <stdlib.h>
#include "contracts.h"

int main(void) {
    int cmd;

    printf("Command: ");
    fflush(stdout);

    while (scanf("%d", &cmd) == 1) {
        if (cmd == 1) {
            float a, b, e;
            if (scanf("%f %f %f", &a, &b, &e) != 3) {
                printf("error: expected a b e\n");
                return 1;
            }
            printf("%f\n", sin_integral(a, b, e));
        } else if (cmd == 2) {
            int n;
            if (scanf("%d", &n) != 1 || n <= 0) {
                printf("error: expected n > 0\n");
                return 1;
            }

            int *array = malloc((size_t)n * sizeof(int));
            if (array == NULL) {
                printf("error: out of memory\n");
                return 1;
            }

            for (int i = 0; i < n; i++) {
                if (scanf("%d", &array[i]) != 1) {
                    printf("error: expected %d numbers\n", n);
                    free(array);
                    return 1;
                }
            }

            sort(array, (size_t)n);

            for (int i = 0; i < n; i++) {
                printf("%d ", array[i]);
            }
            printf("\n");

            free(array);
        } else {
            printf("unknown command\n");
        }

        printf("Command: ");
        fflush(stdout);
    }

    return 0;
}