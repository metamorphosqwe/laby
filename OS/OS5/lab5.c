#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define MAX_USERS 256

struct user {
    char name[64];
    int fd;
};

static struct user users[MAX_USERS];
static int nusers = 0;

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

static int parse_ls(char *line, char **owner, char **group,
                    char **name)
{
    char *p = line, *perm = line, *arrow;
    int i;

    for (i = 0; i < 8; i++) {
        while (*p == ' ' || *p == '\t')
            p++;
        if (*p == '\0')
            return -1;
        if (i == 2)
            *owner = p;
        if (i == 3)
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
    arrow = strstr(p, " -> ");
    if (arrow != NULL)
        *arrow = '\0';
    return 0;
}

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

    (void)umask(0);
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
        memcpy(orig, line, ll);
        orig[ll] = '\n';
        if (parse_ls(line, &owner, &group, &name) < 0)
            continue;
        if (strcmp(group, "root") != 0)
            write_all(1, orig, ll + 1);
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
