/* Лабораторная работа №6, вариант 10.
 * Средство IPC: разделяемая память (shm_open + mmap).
 * Родитель вводит катеты a и b прямоугольного треугольника,
 * кладёт их в разделяемую память и шлёт потомку SIGUSR1.
 * Потомок считает наименьший острый угол (в градусах), кладёт
 * его в ту же память и шлёт родителю SIGUSR2.
 * Сборка: gcc -Wall -Wextra lab6.c -o lab6 -lrt -lm */
#include <fcntl.h>      /* O_RDWR, O_CREAT, O_EXCL */
#include <math.h>       /* atan2, M_PI, isfinite */
#include <signal.h>     /* kill, sigwait, sigprocmask */
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>   /* shm_open, shm_unlink, mmap */
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>   /* waitpid */
#include <unistd.h>

/* имя объекта разделяемой памяти: файл /dev/shm/lab6_triangle */
#define SHM_NAME "/lab6_triangle"

/* Что лежит в разделяемой памяти: два катета (пишет родитель)
 * и результат (пишет потомок). Структура одинакова в обоих
 * процессах, потому что потомок создан через fork. */
struct shared {
    double a;
    double b;
    double angle;
};

/* Наименьший острый угол: он лежит напротив меньшего катета,
 * tg(угла) = меньший / больший. atan2 даёт радианы, переводим
 * в градусы. Второй угол равен 90 минус этот. */
static double min_angle(double a, double b)
{
    double lo = a < b ? a : b;
    double hi = a < b ? b : a;

    return atan2(lo, hi) * 180.0 / M_PI;
}

/* Работа потомка. Сигнал SIGUSR1 заблокирован с помощью
 * sigprocmask ещё в родителе до fork, поэтому он не потеряется,
 * даже если придёт раньше, чем потомок дойдёт до sigwait. */
static void child_work(struct shared *sh, sigset_t *wait_set)
{
    int sig;

    sigwait(wait_set, &sig);   /* ждём SIGUSR1 от родителя */
    printf("Потомок (PID %d) получил сигнал SIGUSR1\n",
           getpid());
    printf("Потомок (PID %d) получил катеты: a = %g, b = %g\n",
           getpid(), sh->a, sh->b);
    /* результат пишем в разделяемую память */
    sh->angle = min_angle(sh->a, sh->b);
    printf("Потомок (PID %d) передал угол: %.4f градусов\n",
           getpid(), sh->angle);
    /* сообщаем родителю, что результат готов */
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

    /* построчная буферизация: порядок сообщений родителя и
     * потомка не ломается при перенаправлении вывода */
    setvbuf(stdout, NULL, _IOLBF, 0);
    sigemptyset(&set1);
    sigaddset(&set1, SIGUSR1);
    sigemptyset(&set2);
    sigaddset(&set2, SIGUSR2);
    sigemptyset(&both);
    sigaddset(&both, SIGUSR1);
    sigaddset(&both, SIGUSR2);
    /* блокируем оба сигнала до fork: потомок унаследует маску */
    sigprocmask(SIG_BLOCK, &both, NULL);

    /* удаляем объект от прошлого запуска (если остался) */
    shm_unlink(SHM_NAME);
    /* создаём объект разделяемой памяти, O_EXCL - только новый */
    fd = shm_open(SHM_NAME, O_RDWR | O_CREAT | O_EXCL, 0600);
    if (fd < 0) {
        perror("shm_open");
        return 1;
    }
    /* задаём размер объекта (по умолчанию он 0 байт) */
    if (ftruncate(fd, sizeof(*sh)) < 0) {
        perror("ftruncate");
        shm_unlink(SHM_NAME);
        return 1;
    }
    /* отображаем объект в адресное пространство процесса */
    sh = mmap(NULL, sizeof(*sh), PROT_READ | PROT_WRITE,
              MAP_SHARED, fd, 0);
    close(fd);              /* дескриптор больше не нужен */
    if (sh == MAP_FAILED) {
        perror("mmap");
        shm_unlink(SHM_NAME);
        return 1;
    }

    /* порождаем потомка: он получает то же отображение памяти */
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
    /* ввод выполняет родитель; проверяем, что оба числа > 0 */
    if (scanf("%lf %lf", &a, &b) != 2 || !(a > 0) || !(b > 0)
        || !isfinite(a) || !isfinite(b)) {
        fprintf(stderr,
                "Ошибка: нужны два числа больше 0\n");
        /* потомок ещё ждёт SIGUSR1 - завершаем его */
        kill(pid, SIGTERM);
        waitpid(pid, NULL, 0);
        munmap(sh, sizeof(*sh));
        shm_unlink(SHM_NAME);
        return 1;
    }
    /* кладём катеты в разделяемую память */
    sh->a = a;
    sh->b = b;
    printf("Родитель (PID %d) передал катеты: a = %g, b = %g\n",
           getpid(), a, b);
    /* разрешаем потомку начать работу */
    kill(pid, SIGUSR1);
    sigwait(&set2, &sig);      /* ждём SIGUSR2 от потомка */
    printf("Родитель (PID %d) получил угол: %.4f градусов\n",
           getpid(), sh->angle);
    waitpid(pid, NULL, 0);     /* убираем зомби-процесс */
    munmap(sh, sizeof(*sh));
    shm_unlink(SHM_NAME);      /* удаляем объект из системы */
    return 0;
}
