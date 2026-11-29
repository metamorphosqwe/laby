#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>

#define MAX_LINE 4096

static size_t length(const char *text)
{
    size_t n = 0;

    while (text[n] != '\0')
        ++n;
    return n;
}

static int write_all(int fd, const char *text, size_t n)
{
    while (n > 0) {
        ssize_t written = write(fd, text, n);

        if (written < 0 && errno == EINTR)
            continue;
        if (written <= 0)
            return -1;
        text += written;
        n -= (size_t)written;
    }
    return 0;
}

static int error(const char *message)
{
    (void)write_all(STDERR_FILENO, message, length(message));
    return 1;
}

static int is_root(const char *group)
{
    return group[0] == 'r' && group[1] == 'o' &&
           group[2] == 'o' && group[3] == 't' &&
           group[4] == '\0';
}

static int process_line(char *line, size_t n)
{
    char copy[MAX_LINE];
    char *p;
    char *mode = NULL;
    char *owner = NULL;
    char *group = NULL;
    char *name;
    char user_file[128] = "user_";
    size_t i;
    size_t field;
    size_t file_length = 5;
    int fd;

    if (n > 0 && line[n - 1] == '\r')
        --n;
    line[n] = '\0';
    for (i = 0; i <= n; ++i)
        copy[i] = line[i];

    p = copy;
    for (field = 0; field < 8; ++field) {
        char *token;

        while (*p == ' ' || *p == '\t')
            ++p;
        if (*p == '\0')
            return 0;
        token = p;
        while (*p != '\0' && *p != ' ' && *p != '\t')
            ++p;
        if (*p != '\0')
            *p++ = '\0';

        if (field == 0)
            mode = token;
        else if (field == 2)
            owner = token;
        else if (field == 3)
            group = token;
    }

    while (*p == ' ' || *p == '\t')
        ++p;
    name = p;
    if (mode == NULL || owner == NULL || group == NULL ||
        mode[0] != '-' || *name == '\0')
        return 0;

    for (i = 0; owner[i] != '\0'; ++i) {
        char c = owner[i];

        if (file_length >= sizeof(user_file) - 5)
            return error("Owner name is too long.\n");
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.'))
            c = '_';
        user_file[file_length++] = c;
    }
    user_file[file_length++] = '.';
    user_file[file_length++] = 't';
    user_file[file_length++] = 'x';
    user_file[file_length++] = 't';
    user_file[file_length] = '\0';

    fd = open(user_file, O_WRONLY | O_CREAT | O_APPEND, 0666);
    if (fd < 0)
        return error("Cannot open user file.\n");
    if (write_all(fd, name, length(name)) < 0 ||
        write_all(fd, "\n", 1) < 0) {
        (void)close(fd);
        return error("Cannot write user file.\n");
    }
    if (close(fd) < 0)
        return error("Cannot close user file.\n");

    if (!is_root(group)) {
        if (write_all(STDOUT_FILENO, line, n) < 0 ||
            write_all(STDOUT_FILENO, "\n", 1) < 0)
            return error("Cannot write standard output.\n");
    }
    return 0;
}

int main(void)
{
    char line[MAX_LINE];
    char ch;
    size_t n = 0;
    ssize_t result;

    while ((result = read(STDIN_FILENO, &ch, 1)) == 1) {
        if (ch == '\n') {
            if (process_line(line, n) != 0)
                return 1;
            n = 0;
        } else {
            if (n >= sizeof(line) - 1)
                return error("Input line is too long.\n");
            line[n++] = ch;
        }
    }
    if (result < 0)
        return error("Cannot read standard input.\n");
    if (n > 0 && process_line(line, n) != 0)
        return 1;
    return 0;
}
