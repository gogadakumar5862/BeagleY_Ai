#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <stdio.h>
#include <string.h>

int main() {
    FILE *tx_log = fopen("tx_log.txt", "w");
    int fd = open("/dev/ttyS3", O_RDWR | O_NOCTTY);
    if (fd < 0 || !tx_log) { perror("open"); return 1; }

    struct termios options;
    tcgetattr(fd, &options);
    cfsetispeed(&options, B115200);
    cfsetospeed(&options, B115200);
    options.c_cflag |= (CLOCAL | CREAD | CS8);
    options.c_lflag = 0;
    tcsetattr(fd, TCSANOW, &options);

    printf("TX mode: Type text (Enter OK), 'q' quit:\n");
    char buf[80];
    while (fgets(buf, sizeof(buf), stdin)) {
        buf[strcspn(buf, "\n")] = 0;
        if (buf[0] == 'q') break;

        write(fd, buf, strlen(buf));
        printf("TX sent: %s\n", buf);
        fprintf(tx_log, "%s\n", buf);
        fflush(tx_log);
    }

    fclose(tx_log);
    close(fd);
    return 0;
}

