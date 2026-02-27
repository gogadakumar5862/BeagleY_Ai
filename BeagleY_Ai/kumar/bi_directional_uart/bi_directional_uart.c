#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <stdio.h>
#include <string.h>

int main() {
    int fd = open("/dev/ttyS3", O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd < 0) { perror("open"); return 1; }

    // Baudrate 115200 setup (clean output kosam)
    struct termios options;
    tcgetattr(fd, &options);
    cfsetispeed(&options, B115200);
    cfsetospeed(&options, B115200);
    options.c_cflag |= (CLOCAL | CREAD | CS8);
    options.c_iflag = 0;
    options.c_oflag = 0;
    options.c_lflag = 0;
    tcsetattr(fd, TCSANOW, &options);

    char tx_buf[80], rx_buf[80];
    printf("TX data type cheyyi (Enter vaddu), 'q' quit: ");
    while (fgets(tx_buf, sizeof(tx_buf), stdin)) {
        tx_buf[strcspn(tx_buf, "\n")] = 0;  // Enter remove
        if (tx_buf[0] == 'q') break;

        // TX send
        write(fd, tx_buf, strlen(tx_buf));
        printf("TX sent: %s\n", tx_buf);

        // RX read (loopback valla return)
        int rx_len = read(fd, rx_buf, sizeof(rx_buf)-1);
        if (rx_len > 0) {
            rx_buf[rx_len] = 0;
            printf("RX got:  %s\n", rx_buf);
        } else {
            printf("RX empty (jumper check)\n");
        }
    }
    close(fd);
    return 0;
}

