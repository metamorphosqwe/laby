#include <fcntl.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define SHM_NAME "/lab6_triangle"

struct shared {
    double a;
    double b;
    double angle;
};

static double min_angle(double a, double b)
{
    double lo = a < b ? a : b;
    double hi = a < b ? b : a;

    return atan2(lo, hi) * 180.0 / M_PI;
}

static void child_work(struct shared *sh, sigset_t *wait_set)
{
    int sig;

    sigwait(wait_set, &sig);
    printf("Потомок (PID %d) получил сигнал SIGUSR1\n",
           getpid());
    printf("Потомок (PID %d) получил катеты: a = %g, b = %g\n",
           getpid(), sh->a, sh->b);
    sh->angle = min_angle(sh->a, sh->b);
    printf("Потомок (PID %d) передал угол: %.4f градусов\n",
           getpid(), sh->angle);
    kill(getppid(), SIGUSR2);
    munmap(sh, sizeof(*sh));
    exit(0);
}

int main(void)
{
    sigset_t set1, set2, both;
    struct shared *sh;
    double a, b;
    pid_t pid;
    int fd, sig;

    setvbuf(stdout, NULL, _IOLBF, 0);
    sigemptyset(&set1);
    sigaddset(&set1, SIGUSR1);
    sigemptyset(&set2);
    sigaddset(&set2, SIGUSR2);
    sigemptyset(&both);
    sigaddset(&both, SIGUSR1);
    sigaddset(&both, SIGUSR2);
    sigprocmask(SIG_BLOCK, &both, NULL);

    shm_unlink(SHM_NAME);
    fd = shm_open(SHM_NAME, O_RDWR | O_CREAT | O_EXCL, 0600);
    if (fd < 0) {
        perror("shm_open");
        return 1;
    }
    if (ftruncate(fd, sizeof(*sh)) < 0) {
        perror("ftruncate");
        shm_unlink(SHM_NAME);
        return 1;
    }
    sh = mmap(NULL, sizeof(*sh), PROT_READ | PROT_WRITE,
              MAP_SHARED, fd, 0);
    close(fd);
    if (sh == MAP_FAILED) {
        perror("mmap");
        shm_unlink(SHM_NAME);
        return 1;
    }

    pid = fork();
    if (pid < 0) {
        perror("fork");
        shm_unlink(SHM_NAME);
        return 1;
    }
    if (pid == 0)
        child_work(sh, &set1);

    printf("Родитель (PID %d) создал потомка (PID %d)\n",
           getpid(), pid);
    printf("Введите катеты прямоугольного треугольника:\n");
    if (scanf("%lf %lf", &a, &b) != 2 || !(a > 0) || !(b > 0)
        || !isfinite(a) || !isfinite(b)) {
        fprintf(stderr,
                "Ошибка: нужны два числа больше 0\n");
        kill(pid, SIGTERM);
        waitpid(pid, NULL, 0);
        munmap(sh, sizeof(*sh));
        shm_unlink(SHM_NAME);
        return 1;
    }
    sh->a = a;
    sh->b = b;
    printf("Родитель (PID %d) передал катеты: a = %g, b = %g\n",
           getpid(), a, b);
    kill(pid, SIGUSR1);
    sigwait(&set2, &sig);
    printf("Родитель (PID %d) получил угол: %.4f градусов\n",
           getpid(), sh->angle);
    waitpid(pid, NULL, 0);
    munmap(sh, sizeof(*sh));
    shm_unlink(SHM_NAME);
    return 0;
}
