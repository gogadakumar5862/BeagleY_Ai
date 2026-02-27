#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <stdio.h>
#include <string.h>
#include <poll.h>

int main() {
    int fd = open("/dev/ttyS3", O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd < 0) { perror("open"); return 1; }

    struct termios options;
    tcgetattr(fd, &options);
    cfsetispeed(&options, B115200); cfsetospeed(&options, B115200);
    options.c_cflag |= (CLOCAL | CREAD | CS8);
    options.c_iflag = options.c_oflag = options.c_lflag = 0;
    tcsetattr(fd, TCSANOW, &options);

    // Stdin non-blocking
    struct termios stdin_opt;
    tcgetattr(0, &stdin_opt);
    stdin_opt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(0, TCSANOW, &stdin_opt);

    char tx_buf[80], rx_buf[80];
    printf("Type chars (no enter), 'q' quit: \n");
   
   // Replace poll section with:
while (1) {
    // Stdin first
    if (read(0, tx_buf, 1) > 0) {  // Single char
        if (tx_buf[0] == 'q') break;
        write(fd, tx_buf, 1);
        printf("TX: %c\n", tx_buf[0]);
        usleep(5000);  // 5ms wait loopback
    }

    // Force RX poll
    struct pollfd uart_fd = {fd, POLLIN, 0};
    if (poll(&uart_fd, 1, 50) > 0) {  // 50ms UART only
        int rx_len = read(fd, rx_buf, sizeof(rx_buf)-1);
        if (rx_len > 0) {
            rx_buf[rx_len] = 0;
            printf("RX: '%s'\n", rx_buf);
        }
    }
}

    close(fd);
    return 0;
}

