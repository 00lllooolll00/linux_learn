#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <string.h>

#define MAGIC     0xEF
#define CMD_CLOSE _IO(MAGIC, 0x1)
#define CMD_OPEN  _IO(MAGIC, 0x2)
#define CMD_SET   _IOW(MAGIC, 0x3, int)

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4)
    {
        fprintf(stderr, "usage: %s <dev_path> <close|open|set>\n", argv[0]);
        return -EINVAL;
    }

    const char *path = argv[1];

    int fd = open(path, O_RDWR);

    if (fd < 0)
    {
        fprintf(stderr, "fail to open %s. err: %s\n", path, strerror(errno));
        return fd;
    }

    char line[64];

    for (;;)
    {
        printf("> ");
        fflush(stdout);

        if (!fgets(line, sizeof(line), stdin)) break;

        int n = 0;
        char cmd[16];
        int err = 0;

        int parsed = sscanf(line, "%15s %d", cmd, &n);
        if (parsed < 1) continue;

        if (!strcmp(cmd, "exit") || !strcmp(cmd, "quit")) break;

        if (!strcmp(cmd, "close"))
        {
            err = ioctl(fd, CMD_CLOSE);
            if (err < 0)
            {
                fprintf(stderr, "fail to close %s. err: %s\n", path, strerror(errno));
            }
        }
        else if (!strcmp(cmd, "open"))
        {
            err = ioctl(fd, CMD_OPEN);
            if (err < 0)
            {
                fprintf(stderr, "fail to open %s. err: %s\n", path, strerror(errno));
            }
        }
        else if (!strcmp(cmd, "set"))
        {
            if (parsed < 2)
            {
                fprintf(stderr, "usage: set <ms>\n");
                continue;
            }

            err = ioctl(fd, CMD_SET, &n);
            if (err < 0)
            {
                fprintf(stderr, "fail to open %s. err: %s\n", path, strerror(errno));
            }
        }
        else
        {
            fprintf(stderr, "unknown cmd: %s\n", cmd);
        }
    }

    close(fd);
    return 0;
}
