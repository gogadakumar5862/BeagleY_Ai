#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>

int main() {
    int fd = open("/dev/i2c-1", O_RDWR);
    if (fd < 0) {
        perror("open /dev/i2c-1");
        return 1;
    }

    // Select MPU6050
    if (ioctl(fd, I2C_SLAVE, 0x68) < 0) {
        perror("I2C_SLAVE");
        close(fd);
        return 1;
    }

    // Wake up sensor: PWR_MGMT_1 = 0x00
    unsigned char buf[2] = {0x6B, 0x00};
    if (write(fd, buf, 2) != 2) {
        perror("wake up write");
        close(fd);
        return 1;
    }

    printf("MPU6050 initialized. Shake/tilt board...\n");
    printf("AccelX\tAccelY\tAccelZ\tGyroZ\n");

    while (1) {
        // Read 14 bytes accel+temp+gyro (burst read)
        unsigned char txbuf[1] = {0x3B};  // Start from ACCEL_XOUT_H
        struct i2c_rdwr_ioctl_data msg_set = {
            .msgs = (struct i2c_msg[]){
                { .addr = 0x68, .flags = 0,           .len = 1, .buf = txbuf }
            },
            .nmsgs = 1
        };
        if (ioctl(fd, I2C_RDWR, &msg_set) < 0) {
            perror("set reg");
            break;
        }

        unsigned char rxbuf[14];
        struct i2c_rdwr_ioctl_data msg_rd = {
            .msgs = (struct i2c_msg[]){
                { .addr = 0x68, .flags = I2C_M_RD | I2C_M_NOSTART, .len = 14, .buf = rxbuf }
            },
            .nmsgs = 1
        };
        if (ioctl(fd, I2C_RDWR, &msg_rd) < 0) {
            perror("read data");
            break;
        }

        // Parse 16-bit values (big-endian)
        short accel_x = (rxbuf[0] << 8) | rxbuf[1];
        short accel_y = (rxbuf[2] << 8) | rxbuf[3];
        short accel_z = (rxbuf[4] << 8) | rxbuf[5];
        short gyro_z  = (rxbuf[12] << 8) | rxbuf[13];

        printf("%6d %6d %6d %6d\n", accel_x, accel_y, accel_z, gyro_z);
        fflush(stdout);
        sleep(1);
    }

    close(fd);
    return 0;
}

