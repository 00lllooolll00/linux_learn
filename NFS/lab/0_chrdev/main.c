#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>

static char user_msg[] = "user message";

int main(int argc, char **argv)
{
    int err = 0;
    if (argc != 3)
    {
        printf("usage: main <filename> <read | write>\r\n");
        return -1;
    }

    const char *filename = argv[1];
    int fd = open(filename, O_RDWR);
    if (fd < 0)
    {
        printf("can`t open file: %s. err: %s\r\n", filename, strerror(errno));
        return -1;
    }

    if (!strcmp(argv[2], "read"))
    {
        char read_buf[50] = { 0 };
        err = read(fd, read_buf, 50);
        if (err < 0)
        {
            printf("fail to read file: %s.\r\n", filename);
            goto fail;
        }

        printf("read ok: %s\r\n", read_buf);
    }
    else if (!strcmp(argv[2], "write"))
    {
        err = write(fd, user_msg, sizeof(user_msg));
        if (err < 0)
        {
            printf("fail to write file: %s.\r\n", filename);
            goto fail;
        }

        printf("write ok: %s\r\n", user_msg);
    }
    else
    {
        printf("usage: main <filename> <read | write>\r\n");
        goto fail;
    }

    return 0;

fail:
    err = close(fd);
    if (err < 0)
    {
        printf("fail to close the file:%s\r\n", filename);
        return -1;
    }
    return err;
}
