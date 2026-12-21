
#include <fcntl.h>
#include <unistd.h>

static size_t str_len(const char *s)
{
    size_t len = 0;
    while (s[len] != '\0')
    {
        len++;
    }
    return len;
}

static int write_all_line(int fd, const char *buf, size_t len)
{
    size_t written = 0;
    while (written < len)
    {
        ssize_t n = write(fd, buf + written, len - written);
        if (n < 0)
        {
            return -1;
        }
        written += (size_t)n;
    }

    const char nl = '\n';
    written = 0;
    while (written < 1)
    {
        ssize_t n = write(fd, &nl + written, 1 - written);
        if (n < 0)
        {
            return -1;
        }
        written += (size_t)n;
    }

    return 0;
}

int main(int argc, char *argv[])
{
    int fd = open("output.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    int buffer = 4096;
    if (argc < 3)
    {
        const char msg[] = "missing variables\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
    }
    if (argc = 4) { buffer = strtol(argv[3], NULL, 10);}

    if(buffer < 64 | buffer> 1048576){ // smaller than 4^3 or bigger than 4^10
        const char msg[] = "buffer out of range\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
    }

    if (fd < 0)
    {
        return 1;
    }

    close(fd);
    return 0;
}