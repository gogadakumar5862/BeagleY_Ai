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
    
    while (1) {
        // Check stdin + UART ready
        struct pollfd fds[2] = {{0, POLLIN, 0}, {fd, POLLIN, 0}};
        int ret = poll(fds, 2, 1000);  // 1sec timeout
        
        if (fds[0].revents & POLLIN) {
            int len = read(0, tx_buf, sizeof(tx_buf)-1);
            if (len > 0) {
                tx_buf[len] = 0;
                if (tx_buf[0] == 'q') break;
                write(fd, tx_buf, len);
                printf("TX: %s\n", tx_buf);
            }
        }
        
        if (fds[1].revents & POLLIN) {
            int rx_len = read(fd, rx_buf, sizeof(rx_buf)-1);
            if (rx_len > 0) {
                rx_buf[rx_len] = 0;
                printf("RX: %s\n", rx_buf);
            }
        }
    }
    close(fd);
    return 0;
}

