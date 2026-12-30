#include <stdio.h>
#include <stdint.h>
#include <errno.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "usage: %s <dev_path>\r\n", argv[0]);
        return -EINVAL;
    }

    const char *path = argv[1];

    int fd = open(path, O_RDONLY);
    if (fd < 0)
    {
        fprintf(stderr, "fail to open %s. err: %s.\r\n", path, strerror(-fd));
        return fd;
    }

    uint32_t value = 0;
    for (;;)
    {
        ssize_t n = read(fd, &value, sizeof(value));

        if (value == 1) printf("key 0 pressed\r\n");
    }

    int err = close(fd);

    return err;
}
