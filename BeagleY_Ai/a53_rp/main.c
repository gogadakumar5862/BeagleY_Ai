#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#define RPMSG_DEV "/dev/rpmsg0"
#define BUFFER_SIZE 256

int main()
{
    int fd = open(RPMSG_DEV, O_RDWR);
    if (fd < 0)
    {
        perror("Failed to open RPMsg device");
        return 1;
    }

    char send_buf[BUFFER_SIZE];
    char recv_buf[BUFFER_SIZE];

    while (1)
    {
        printf("Enter message to R5F: ");
        if (!fgets(send_buf, BUFFER_SIZE, stdin))
            break;

        size_t len = strlen(send_buf);
        if (send_buf[len-1] == '\n') send_buf[len-1] = '\0';

        write(fd, send_buf, strlen(send_buf)+1);

        int n = read(fd, recv_buf, BUFFER_SIZE);
        if (n > 0)
        {
            recv_buf[n] = '\0';
            printf("R5F replied: %s\n", recv_buf);
        }
    }

    close(fd);
    return 0;
}

