#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <stdio.h>

int main() {
    FILE *rx_log = fopen("rx_log.txt", "w");
    int fd = open("/dev/ttyS3", O_RDONLY | O_NOCTTY);
    if (fd < 0 || !rx_log) { perror("open"); return 1; }

    struct termios options;
    tcgetattr(fd, &options);
    cfsetispeed(&options, B115200);
    options.c_cflag |= (CLOCAL | CREAD | CS8);
    options.c_lflag = 0;
    tcsetattr(fd, TCSANOW, &options);

    printf("RX mode: Listening...\n");
    char buf[100];
    while (1) {
        int len = read(fd, buf, sizeof(buf)-1);
        if (len > 0) {
            buf[len] = 0;
            printf("RX got: %s\n", buf);
            fprintf(rx_log, "%s", buf);
            fflush(rx_log);
        }
    }
    fclose(rx_log);
    close(fd);
    return 0;
}

