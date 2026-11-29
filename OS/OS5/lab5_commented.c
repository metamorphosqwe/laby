/* Лабораторная №5, вариант 6.
 * Вход (stdin): вывод `ls -l /var`.
 * Часть II: в stdout - строки о файлах, группа которых НЕ root.
 * Часть III: для каждого владельца файл files_<владелец>.txt
 * со списком имён его файлов (все строки входа). */
#include <fcntl.h>   /* open, O_WRONLY, O_CREAT, O_TRUNC */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

/* максимум различных владельцев (размер таблицы) */
#define MAX_USERS 256

/* запись таблицы: владелец и открытый дескриптор его файла */
struct user {
    char name[64];
    int fd;
};

static struct user users[MAX_USERS];
static int nusers = 0;

/* write может записать меньше байт - пишем в цикле */
static int write_all(int fd, const char *buf, size_t n)
{
    while (n > 0) {
        ssize_t w = write(fd, buf, n);
        if (w < 0)
            return -1;
        buf += w;
        n -= (size_t)w;
    }
    return 0;
}

/* Разбор строки ls -l: 8 полей (права, ссылки, владелец,
 * группа, размер, месяц, число, время/год), дальше - имя
 * (может содержать пробелы, поэтому берём весь остаток).
 * Строка "total N" и мусор отбрасываются проверкой прав:
 * первый символ - тип файла, длина >= 10. */
static int parse_ls(char *line, char **owner, char **group,
                    char **name)
{
    /* p бежит по строке, perm - первое поле (права) */
    char *p = line, *perm = line, *arrow;
    int i;

    for (i = 0; i < 8; i++) {
        while (*p == ' ' || *p == '\t')
            p++;
        if (*p == '\0')
            return -1;
        if (i == 2)             /* 3-е поле - владелец */
            *owner = p;
        if (i == 3)             /* 4-е поле - группа */
            *group = p;
        while (*p != '\0' && *p != ' ' && *p != '\t')
            p++;
        if (*p == '\0')
            return -1;
        *p++ = '\0';
    }
    if (strlen(perm) < 10 || strchr("-dlcbps", perm[0]) == NULL)
        return -1;
    while (*p == ' ' || *p == '\t')
        p++;
    if (*p == '\0')
        return -1;
    *name = p;
    /* у символьной ссылки имя "lock -> /run/lock": берём
     * только имя самой ссылки */
    arrow = strstr(p, " -> ");
    if (arrow != NULL)
        *arrow = '\0';
    return 0;
}

/* Возвращает дескриптор файла владельца. Первый раз файл
 * создаётся с O_TRUNC (старое содержимое стирается), потом
 * дескриптор берётся из таблицы - файл не открывается заново. */
static int user_fd(const char *owner)
{
    char path[128];
    int i, fd;

    for (i = 0; i < nusers; i++)
        if (strcmp(users[i].name, owner) == 0)
            return users[i].fd;
    if (nusers == MAX_USERS || strlen(owner) >= 64)
        return -1;
    snprintf(path, sizeof(path), "files_%s.txt", owner);
    /* "/" в имени запрещён - заменяем, чтобы не выйти из
     * текущего каталога */
    for (char *c = path; *c != '\0'; c++)
        if (*c == '/')
            *c = '_';
    fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0)
        return -1;
    strcpy(users[nusers].name, owner);
    users[nusers].fd = fd;
    nusers++;
    return fd;
}

/* Читает весь stdin (fd 0); read()==0 - конец данных */
static char *read_stdin(void)
{
    size_t cap = 4096, used = 0;
    char *buf = malloc(cap + 1);

    if (buf == NULL)
        return NULL;
    for (;;) {
        ssize_t r;
        if (used == cap) {
            char *t = realloc(buf, cap * 2 + 1);
            if (t == NULL) {
                free(buf);
                return NULL;
            }
            buf = t;
            cap *= 2;
        }
        r = read(0, buf + used, cap - used);
        if (r < 0) {
            free(buf);
            return NULL;
        }
        if (r == 0)
            break;
        used += (size_t)r;
    }
    buf[used] = '\0';
    return buf;
}

int main(void)
{
    char *data, *line, *next;
    int i;

    /* umask(0): права файлов будут ровно 0644 */
    (void)umask(0);
    /* не умирать, если head закрыл конвейер раньше */
    signal(SIGPIPE, SIG_IGN);
    data = read_stdin();
    if (data == NULL) {
        write_all(2, "Can't read stdin\n", 17);
        return 1;
    }
    for (line = data; *line != '\0'; line = next) {
        char *nl = strchr(line, '\n');
        char *owner, *group, *name, orig[1024];
        size_t ll;
        int fd;

        if (nl != NULL) {
            *nl = '\0';
            next = nl + 1;
        } else {
            next = line + strlen(line);
        }
        ll = strlen(line);
        if (ll == 0 || ll >= sizeof(orig) - 1)
            continue;
        /* parse_ls портит строку (ставит '\0'), поэтому
         * сначала сохраняем исходную для вывода */
        memcpy(orig, line, ll);
        orig[ll] = '\n';
        if (parse_ls(line, &owner, &group, &name) < 0)
            continue;
        /* часть II: группа не root -> stdout (fd 1) */
        if (strcmp(group, "root") != 0)
            write_all(1, orig, ll + 1);
        /* часть III: имя файла - в файл его владельца */
        fd = user_fd(owner);
        if (fd < 0) {
            write_all(2, "Can't open file\n", 16);
            continue;
        }
        write_all(fd, name, strlen(name));
        write_all(fd, "\n", 1);
    }
    for (i = 0; i < nusers; i++)
        if (close(users[i].fd) < 0)
            write_all(2, "Can't close file\n", 17);
    free(data);
    return 0;
}
