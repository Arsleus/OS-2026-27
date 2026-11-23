#include <errno.h>
#include <unistd.h>

#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>

typedef struct {
    int result;
    int status;
} SharedData;

int send_result(SharedData *shared,
                sem_t *sem_write,
                sem_t *sem_read,
                int result,
                int status) {
    while (sem_wait(sem_write) == -1) {
        if (errno == EINTR) {
            continue;
        }

        write(STDERR_FILENO, "Ошибка ожидания семафора\n", 47);
        return -1;
    }

    shared->result = result;
    shared->status = status;

    if (sem_post(sem_read) == -1) {
        write(STDERR_FILENO, "Ошибка уведомления родителя\n", 53);
        return -1;
    }

    return 0;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        write(STDERR_FILENO, "Ошибка аргументов\n", 34);
        return 1;
    }

    const char *shm_name = argv[1];
    const char *sem_write_name = argv[2];
    const char *sem_read_name = argv[3];

    int shm_fd = shm_open(shm_name, O_RDWR, 0);

    if (shm_fd == -1) {
        write(STDERR_FILENO, "Ошибка открытия общей памяти\n", 54);
        return 1;
    }
    char ch;
    int current_num = 0;
    int first_in_line = 1; 
    int base_num = 0;      
    int has_digits = 0;    
    int sign = 1;

    SharedData *shared = mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);

    if (shared == MAP_FAILED) {
        write(STDERR_FILENO, "Ошибка отображения общей памяти\n", 60);
        close(shm_fd);
        return 1;
    }

    sem_t *sem_write = sem_open(sem_write_name, 0);

    if (sem_write == SEM_FAILED) {
        write(STDERR_FILENO, "Ошибка открытия семафора\n", 47);
        munmap(shared, sizeof(SharedData));
        close(shm_fd);
        return 1;
    }

    sem_t *sem_read = sem_open(sem_read_name, 0);

    if (sem_read == SEM_FAILED) {
        write(STDERR_FILENO, "Ошибка открытия семафора\n", 47);
        sem_close(sem_write);
        munmap(shared, sizeof(SharedData));
        close(shm_fd);
        return 1;
    }

    while (1) {
        ssize_t bytes_read = read(STDIN_FILENO, &ch, 1);

        if (bytes_read == -1) {
            if (errno == EINTR) {
                continue;
            }

            write(STDERR_FILENO, "Ошибка чтения\n", 26);

            sem_close(sem_read);
            sem_close(sem_write);
            munmap(shared, sizeof(SharedData));
            close(shm_fd);

            return 1;
        }

        if (bytes_read == 0) {
            break;
        }

        if (ch == '-' && !has_digits) {
            sign = -1;
            continue;
        }

        if (ch >= '0' && ch <= '9') {
            current_num = current_num * 10 + (ch - '0');
            has_digits = 1;
        }
        else if (ch == ' ' || ch == '\n' || ch == '\r') {
            if (has_digits) {
                current_num *= sign;

                if (first_in_line) {
                    base_num = current_num;
                    first_in_line = 0;
                } else {
                    if (current_num == 0) {
                        int send_status = send_result(
                            shared, sem_write, sem_read, 0, 2
                        );

                        sem_close(sem_read);
                        sem_close(sem_write);
                        munmap(shared, sizeof(SharedData));
                        close(shm_fd);

                        if (send_status == -1) {
                            return 1;
                        }

                        return 2;
                    }

                    base_num /= current_num;
                }

                current_num = 0;
                has_digits = 0;
                sign = 1;
            }

            if (ch == '\n' || ch == '\r') {
                if (!first_in_line) {
                    if (send_result(shared, sem_write, sem_read,
                                    base_num, 0) == -1) {
                        sem_close(sem_read);
                        sem_close(sem_write);
                        munmap(shared, sizeof(SharedData));
                        close(shm_fd);

                        return 1;
                    }
                }

                first_in_line = 1;
            }
        }
    }

    if (has_digits) {
        current_num *= sign;

        if (first_in_line) {
            base_num = current_num;
            first_in_line = 0;
        } else {
            if (current_num == 0) {
                int send_status = send_result(shared, sem_write, sem_read, 0, 2);
                sem_close(sem_read);
                sem_close(sem_write);
                munmap(shared, sizeof(SharedData));
                close(shm_fd);

                if (send_status == -1) {
                    return 1;
                }

                return 2;
            }

            base_num /= current_num;
        }
    }

    if (!first_in_line) {
        if (send_result(shared, sem_write, sem_read, base_num, 0) == -1) {
            sem_close(sem_read);
            sem_close(sem_write);
            munmap(shared, sizeof(SharedData));
            close(shm_fd);
            return 1;
        }
    }

    if (send_result(shared, sem_write, sem_read, 0, 1) == -1) {
        sem_close(sem_read);
        sem_close(sem_write);
        munmap(shared, sizeof(SharedData));
        close(shm_fd);
        return 1;
    }

    sem_close(sem_read);
    sem_close(sem_write);
    munmap(shared, sizeof(SharedData));
    close(shm_fd);

    return 0;
}
