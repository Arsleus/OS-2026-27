#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <dlfcn.h>

typedef float (*sin_integral_func)(float, float, float);
typedef int *(*sort_func)(int *, size_t);

int main(int argc, char **argv) {
    if (argc < 3) {
        printf("usage: %s ./lib1.so ./lib2.so\n", argv[0]);
        return 1;
    }

    void *libs[2];
    sin_integral_func integrals[2];
    sort_func sorts[2];

    for (int i = 0; i < 2; i++) {
        libs[i] = dlopen(argv[i + 1], RTLD_LOCAL | RTLD_NOW);
        if (libs[i] == NULL) {
            printf("error: %s\n", dlerror());
            return 1;
        }

        integrals[i] = (sin_integral_func)dlsym(libs[i], "sin_integral");
        sorts[i] = (sort_func)dlsym(libs[i], "sort");
        if (integrals[i] == NULL || sorts[i] == NULL) {
            printf("error: %s\n", dlerror());
            return 1;
        }
    }

    int cur = 0;
    int cmd;

    printf("Command: ");
    fflush(stdout);

    while (scanf("%d", &cmd) == 1) {
        if (cmd == 0) {
            cur = 1 - cur;
            printf("switched to library %d\n", cur + 1);
        } else if (cmd == 1) {
            float a, b, e;
            if (scanf("%f %f %f", &a, &b, &e) != 3) {
                printf("error: expected a b e\n");
                return 1;
            }
            printf("%f\n", integrals[cur](a, b, e));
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

            sorts[cur](array, (size_t)n);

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

    dlclose(libs[0]);
    dlclose(libs[1]);
    return 0;
}