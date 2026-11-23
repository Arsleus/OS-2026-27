#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <errno.h>
#include <sys/mman.h>
#include <semaphore.h>

typedef struct {
    int result;
    int status;
} SharedData;

int my_strlen(const char *str) {
    int len = 0;

    while (str[len] != '\0') {
        len++;
    }

    return len;
}

void print_string(const char *str) {
    write(STDOUT_FILENO, str, my_strlen(str));
}

void make_name(char *name, const char *prefix, pid_t pid) {
    int pos = 0;

    while (prefix[pos] != '\0') {
        name[pos] = prefix[pos];
        pos++;
    }

    char digits[32];
    int count = 0;
    unsigned long value = (unsigned long)pid;

    do {
        digits[count++] = '0' + value % 10;
        value /= 10;
    } while (value > 0);

    while (count > 0) {
        name[pos++] = digits[--count];
    }

    name[pos] = '\0';
}

void print_int(int num) {
    char buffer[32];
    int pos = 0;
    long long value = num;

    if (value < 0) {
        buffer[pos++] = '-';
        value = -value;
    }

    char digits[32];
    int count = 0;

    do {
        digits[count++] = '0' + value % 10;
        value /= 10;
    } while (value > 0);

    while (count > 0) {
        buffer[pos++] = digits[--count];
    }

    buffer[pos++] = '\n';

    write(STDOUT_FILENO, buffer, pos);
}

void notify_parent_error(SharedData *shared,
                         sem_t *sem_write,
                         sem_t *sem_read) {
    while (sem_wait(sem_write) == -1) {
        if (errno == EINTR) {
            continue;
        }

        write(STDERR_FILENO, "Ошибка sem_wait\n", 22);
        return;
    }

    shared->result = 0;
    shared->status = 3;

    if (sem_post(sem_read) == -1) {
        write(STDERR_FILENO, "Ошибка sem_post\n", 22);
    }
}

int main() {
    char shm_name[64];
    char sem_write_name[64];
    char sem_read_name[64];

    pid_t parent_pid = getpid();

    make_name(shm_name, "/lab3_shm_", parent_pid);
    make_name(sem_write_name, "/lab3_write_", parent_pid);
    make_name(sem_read_name, "/lab3_read_", parent_pid);

    char filename[256];

    print_string("Введите имя файла: ");

    ssize_t bytes_read = read(
        STDIN_FILENO,
        filename,
        sizeof(filename) - 1
    );

    if (bytes_read <= 0) {
        write(STDERR_FILENO, "Ошибка чтения\n", 26);
        return 1;
    }

    filename[bytes_read] = '\0';

    for (int i = 0; i < bytes_read; i++) {
        if (filename[i] == '\n' || filename[i] == '\r') {
            filename[i] = '\0';
            break;
        }
    }

    int file_fd = open(filename, O_RDONLY);

    if (file_fd == -1) {
        write(STDERR_FILENO, "Ошибка open\n", 18);
        return 1;
    }

    int shm_fd = shm_open(
        shm_name,
        O_CREAT | O_EXCL | O_RDWR,
        0600
    );

    if (shm_fd == -1) {
        write(STDERR_FILENO, "Ошибка shm_open\n", 22);

        close(file_fd);
        return 1;
    }

    if (ftruncate(shm_fd, sizeof(SharedData)) == -1) {
        write(STDERR_FILENO, "Ошибка ftruncate\n", 23);

        close(shm_fd);
        shm_unlink(shm_name);
        close(file_fd);

        return 1;
    }

    SharedData *shared = mmap(
        NULL,
        sizeof(SharedData),
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        shm_fd,
        0
    );

    if (shared == MAP_FAILED) {
        write(STDERR_FILENO, "Ошибка mmap\n", 18);

        close(shm_fd);
        shm_unlink(shm_name);
        close(file_fd);

        return 1;
    }

    sem_t *sem_write = sem_open(
        sem_write_name,
        O_CREAT | O_EXCL,
        0600,
        1
    );

    if (sem_write == SEM_FAILED) {
        write(STDERR_FILENO, "Ошибка sem_open\n", 22);

        munmap(shared, sizeof(SharedData));
        close(shm_fd);
        shm_unlink(shm_name);
        close(file_fd);

        return 1;
    }

    sem_t *sem_read = sem_open(
        sem_read_name,
        O_CREAT | O_EXCL,
        0600,
        0
    );

    if (sem_read == SEM_FAILED) {
        write(STDERR_FILENO, "Ошибка sem_open\n", 22);

        sem_close(sem_write);
        sem_unlink(sem_write_name);

        munmap(shared, sizeof(SharedData));
        close(shm_fd);
        shm_unlink(shm_name);
        close(file_fd);

        return 1;
    }

    pid_t pid = fork();

    if (pid == -1) {
        write(STDERR_FILENO, "Ошибка fork\n", 18);

        sem_close(sem_read);
        sem_close(sem_write);
        sem_unlink(sem_read_name);
        sem_unlink(sem_write_name);

        munmap(shared, sizeof(SharedData));
        close(shm_fd);
        shm_unlink(shm_name);
        close(file_fd);

        return 1;
    }

    if (pid == 0) {
        if (dup2(file_fd, STDIN_FILENO) == -1) {
            write(STDERR_FILENO, "Ошибка dup2\n", 18);

            notify_parent_error(shared, sem_write, sem_read);

            _exit(1);
        }

        close(file_fd);
        close(shm_fd);

        char *args[] = {
            "./server",
            shm_name,
            sem_write_name,
            sem_read_name,
            NULL
        };

        execv(args[0], args);

        write(STDERR_FILENO, "Ошибка execv\n", 19);

        notify_parent_error(shared, sem_write, sem_read);

        _exit(1);
    }

    close(file_fd);

    int exit_code = 0;

    print_string("Результаты от сервера:\n");

    while (1) {
        int wait_result;

        do {
            wait_result = sem_wait(sem_read);
        } while (wait_result == -1 && errno == EINTR);

        if (wait_result == -1) {
            write(STDERR_FILENO, "Ошибка sem_wait\n", 22);

            exit_code = 1;
            break;
        }

        int result = shared->result;
        int message_status = shared->status;

        if (message_status == 0) {
            print_int(result);

            if (sem_post(sem_write) == -1) {
                write(STDERR_FILENO, "Ошибка sem_post\n", 22);

                exit_code = 1;
                break;
            }
        }
        else if (message_status == 1) {
            break;
        }
        else if (message_status == 2) {
            print_string("Обнаружено деление на ноль\n");

            exit_code = 2;
            break;
        }
        else if (message_status == 3) {
            print_string("Ошибка в дочернем процессе\n");

            exit_code = 1;
            break;
        }
    }

    int child_status;
    pid_t wait_result;

    do {
        wait_result = waitpid(pid, &child_status, 0);
    } while (wait_result == -1 && errno == EINTR);

    if (wait_result == -1) {
        write(STDERR_FILENO, "Ошибка waitpid\n", 21);
        exit_code = 1;
    }
    else if (!WIFEXITED(child_status)) {
        print_string("Дочерний процесс завершился аварийно\n");
        exit_code = 1;
    }
    else if (WEXITSTATUS(child_status) != 0 && exit_code == 0) {
        exit_code = WEXITSTATUS(child_status);
    }

    sem_close(sem_read);
    sem_close(sem_write);

    sem_unlink(sem_read_name);
    sem_unlink(sem_write_name);

    munmap(shared, sizeof(SharedData));
    close(shm_fd);
    shm_unlink(shm_name);

    return exit_code;
}

