
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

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
    if (argc < 3)
    {
        const char msg[] = "missing variables\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        return 1;
    }
    int buffer = 4096;
    if (argc == 4)
    {
        buffer = strtol(argv[3], NULL, 10);
    }
    
    if (buffer < 64 | buffer > 1048576)
    { // smaller than 4^3 or bigger than 4^10
        const char msg[] = "buffer out of range\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
    }

    int in_fd = open(argv[1], O_RDONLY);

    if (in_fd < 0)
    {
        const char msg[] = "there is no file by that name\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        return 1;
    }

    struct stat st;
    if (fstat(in_fd, &st) < 0)
    {
        return 1;
    }

    if (S_ISDIR(st.st_mode))
    {
        const char msg[] = "its a directory\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        close(in_fd);
        return 1;
    }
    if (S_ISFIFO(st.st_mode))
    {
        const char msg[] = "its a FIFO file\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        close(in_fd);
        return 1;
    }
    if (!S_ISREG(st.st_mode))
    {
        const char msg[] = "not a regular file\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        close(in_fd);
        return 1;
    }

    char *buf = malloc((size_t)buffer);
    if (!buf)
    {
        close(in_fd);
        return 1;
    }

    int overwrite = 1;
    if (access(argv[2], F_OK) == 0)
    {
        const char msg1[] = "Destination File ";
        const char msg3[] = " already exists. Copying will overwrite its contents: Do you want to continue? (y/n)\n";
        size_t dst_len = 0;
        while (argv[2][dst_len] != '\0') dst_len++;

        for (;;)
        {
            write(STDERR_FILENO, msg1, sizeof(msg1) - 1);
            write(STDERR_FILENO, argv[2], dst_len);
            write(STDERR_FILENO, msg3, sizeof(msg3) - 1);

            char ans[16];
            ssize_t n = read(STDIN_FILENO, ans, sizeof(ans));
            if (n <= 0)
            {
                overwrite = 0;
                break;
            }
            if (ans[0] == 'y' || ans[0] == 'Y')
            {
                overwrite = 1;
                break;
            }
            if (ans[0] == 'n' || ans[0] == 'N')
            {
                overwrite = 0;
                break;
            }
        }
    }

    if (!overwrite)
    {
        free(buf);
        close(in_fd);
        return 0;
    }

    int out_fd = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out_fd < 0)
    {
        const char msg[] = "cant open destination file\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        free(buf);
        close(in_fd);
        return 1;
    }

    for (;;)
    {
        ssize_t n = read(in_fd, buf, (size_t)buffer);
        if (n < 0)
        {
            const char msg[] = "read error\n";
            write(STDERR_FILENO, msg, sizeof(msg) - 1);
            free(buf);
            close(out_fd);
            close(in_fd);
            return 1;
        }
        if (n == 0) break;

        ssize_t off = 0;
        while (off < n)
        {
            ssize_t w = write(out_fd, buf + off, (size_t)(n - off));
            if (w < 0)
            {
                const char msg[] = "write error\n";
                write(STDERR_FILENO, msg, sizeof(msg) - 1);
                free(buf);
                close(out_fd);
                close(in_fd);
                return 1;
            }
            off += w;
        }
    }

    free(buf);
    close(out_fd);
    close(in_fd);
    return 0;
}