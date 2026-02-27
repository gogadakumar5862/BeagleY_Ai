#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <string.h>

int main()
{
    int fd;
    struct termios uart;

    char tx_buf[100];
    char rx_buf[100]="harshavardhan";

    /* 1. Open UART */
    fd = open("/dev/ttyS3", O_RDWR | O_NOCTTY);
    if (fd < 0) {
        perror("UART open failed");
        return 1;
    }

    /* 2. UART settings */
    tcgetattr(fd, &uart);

    cfsetispeed(&uart, B115200);
    cfsetospeed(&uart, B115200);

    uart.c_cflag = B115200 | CS8 | CLOCAL | CREAD;
    uart.c_iflag = 0;
    uart.c_oflag = 0;
    uart.c_lflag = 0;

    tcsetattr(fd, TCSANOW, &uart);

    printf("UART Loopback Test\n");
    printf("Type message and press ENTER (type 'q' to quit)\n");

    while (1) {
        /* 3. Read from keyboard */
        printf("TX: ");
        fgets(tx_buf, sizeof(tx_buf), stdin);

        if (tx_buf[0] == 'q')
            break;

        /* 4. Send to UART */
        write(fd, tx_buf, strlen(tx_buf));

        /* 5. Read from UART */
        int len = read(fd, rx_buf, sizeof(rx_buf) - 1);
        if (len > 0) {
            rx_buf[len] = '\0';
            printf("RX: %s\n", rx_buf);
        }
    }

    close(fd);
    return 0;
}
