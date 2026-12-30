#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>

int main(int argc, char **argv)
{
    if (argc != 3)
    {
        fprintf(stderr, "usage: %s <dev_path> <0 | 1>\r\n", argv[0]);
        return -EINVAL;
    }

    const char *path = argv[1];

    int fd = open(path, O_RDWR);
    if (fd < 0)
    {
        fprintf(stderr, "fail to open %s. err: %s.\r\n", path, strerror(-fd));
        return fd;
    }

    int state = atoi(argv[2]);
    if (state != 1 && state)
    {
        fprintf(stderr, "usage: %s <dev_path> <0 | 1>\r\n", argv[0]);
        return -EINVAL;
    }

    ssize_t n = write(fd, &state, 1);
    if (n < 0)
    {
        fprintf(stderr, "fail to write %s. err: %s.\r\n", path, strerror(-n));
        return n;
    }

    int err = close(fd);
    if (err < 0)
    {
        fprintf(stderr, "fail to close %s. err: %s.\r\n", path, strerror(-err));
        return err;
    }

    return 0;
}
