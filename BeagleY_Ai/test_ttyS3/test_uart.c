#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>

int main() {
    int fd = open("/dev/ttyS3", O_RDWR);
    if (fd < 0) {
        perror("open");
        return 1;
    }

    const char *msg = "Hello from Linux A53 over UART0!\n";
    for (int i = 0; i < 10; i++) {
        write(fd, msg, strlen(msg));
        sleep(1);
    }

    close(fd);
    return 0;
}

