#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <stdlib.h>   // for abs()
#include <stdint.h>   // for int16_t

// Moving average buffers (5 samples)
#define AVG_SAMPLES 5
static short avg_x_buf[AVG_SAMPLES] = {0};
static short avg_y_buf[AVG_SAMPLES] = {0};
static short avg_z_buf[AVG_SAMPLES] = {0};
static short avg_gz_buf[AVG_SAMPLES] = {0};
static int avg_idx = 0;

static short offset_x = 0, offset_y = 0, offset_z = 0, offset_gz = 0;
static int calibrated = 0;

short get_average(short *buf, short new_val) {
    buf[avg_idx] = new_val;
    avg_idx = (avg_idx + 1) % AVG_SAMPLES;
    long sum = 0;
    for (int i = 0; i < AVG_SAMPLES; i++) {
        sum += buf[i];
    }
    return (short)(sum / AVG_SAMPLES);
}

// Simple write helper
int i2c_write_reg(int fd, uint8_t reg, uint8_t val) {
    unsigned char buf[2] = {reg, val};
    return write(fd, buf, 2) == 2 ? 0 : -1;
}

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

    // Optimal settings for accuracy + low noise
    printf("Configuring MPU6050 for accuracy...\n");
    if (i2c_write_reg(fd, 0x1C, 0x00) < 0) perror("ACCEL_CONFIG");
    if (i2c_write_reg(fd, 0x1B, 0x00) < 0) perror("GYRO_CONFIG"); 
    if (i2c_write_reg(fd, 0x1A, 0x06) < 0) perror("CONFIG DLPF");  // 5Hz low-pass filter
    usleep(10000);  // Let settle

    // Wake up sensor
    if (i2c_write_reg(fd, 0x6B, 0x00) < 0) {
        perror("wake up write");
        close(fd);
        return 1;
    }
    usleep(10000);

    printf("MPU6050 ready. Keep board STILL for calibration (10 sec)...\n");
    
    // Auto calibration
    long sum_x=0, sum_y=0, sum_z=0, sum_gz=0;
    int cal_samples = 100;
    
    for (int i = 0; i < cal_samples; i++) {
        // Set register pointer
        unsigned char txbuf[1] = {0x3B};
        struct i2c_rdwr_ioctl_data msg_set = {
            .msgs = (struct i2c_msg[]){ { .addr = 0x68, .flags = 0, .len = 1, .buf = txbuf } },
            .nmsgs = 1
        };
        if (ioctl(fd, I2C_RDWR, &msg_set) < 0) {
            perror("cal set reg");
            close(fd);
            return 1;
        }

        // Read 14 bytes
        unsigned char rxbuf[14];
        struct i2c_rdwr_ioctl_data msg_rd = {
            .msgs = (struct i2c_msg[]){ { .addr = 0x68, .flags = I2C_M_RD | I2C_M_NOSTART, .len = 14, .buf = rxbuf } },
            .nmsgs = 1
        };
        if (ioctl(fd, I2C_RDWR, &msg_rd) < 0) {
            perror("cal read");
            close(fd);
            return 1;
        }

        // Parse
        int16_t ax = (rxbuf[0] << 8) | rxbuf[1];
        int16_t ay = (rxbuf[2] << 8) | rxbuf[3];
        int16_t az = (rxbuf[4] << 8) | rxbuf[5];
        int16_t gz = (rxbuf[12] << 8) | rxbuf[13];

        sum_x += ax; sum_y += ay; sum_z += az; sum_gz += gz;
        usleep(100000);  // 100ms, total 10 sec
    }

    // Calculate offsets (Z subtract 1g = 16384 for ±2g)
    offset_x = sum_x / cal_samples;
    offset_y = sum_y / cal_samples;
    offset_z = sum_z / cal_samples - 16384;
    offset_gz = sum_gz / cal_samples;
    
    calibrated = 1;
    printf("Calibration done!\n");
    printf("Offsets: AX=%d AY=%d AZ=%d GZ=%d\n", offset_x, offset_y, offset_z, offset_gz);
    printf("\nRaw        CorrRaw     g-units   GyroZ_corr\n");
    printf("------------------------------------------------\n");

    // Main loop
    while (1) {
        // Set register pointer
        unsigned char txbuf[1] = {0x3B};
        struct i2c_rdwr_ioctl_data msg_set = {
            .msgs = (struct i2c_msg[]){ { .addr = 0x68, .flags = 0, .len = 1, .buf = txbuf } },
            .nmsgs = 1
        };
        if (ioctl(fd, I2C_RDWR, &msg_set) < 0) {
            perror("set reg");
            break;
        }

        // Read 14 bytes
        unsigned char rxbuf[14];
        struct i2c_rdwr_ioctl_data msg_rd = {
            .msgs = (struct i2c_msg[]){ { .addr = 0x68, .flags = I2C_M_RD | I2C_M_NOSTART, .len = 14, .buf = rxbuf } },
            .nmsgs = 1
        };
        if (ioctl(fd, I2C_RDWR, &msg_rd) < 0) {
            perror("read data");
            break;
        }

        // Parse raw
        short accel_x = (rxbuf[0] << 8) | rxbuf[1];
        short accel_y = (rxbuf[2] << 8) | rxbuf[3];
        short accel_z = (rxbuf[4] << 8) | rxbuf[5];
        short gyro_z  = (rxbuf[12] << 8) | rxbuf[13];

        // Apply offsets
        short corr_x = accel_x - offset_x;
        short corr_y = accel_y - offset_y;
        short corr_z = accel_z - offset_z;
        short corr_gz = gyro_z - offset_gz;

        // Apply moving average (5 samples)
        short avg_x = get_average(avg_x_buf, corr_x);
        short avg_y = get_average(avg_y_buf, corr_y);
        short avg_z = get_average(avg_z_buf, corr_z);
        short avg_gz = get_average(avg_gz_buf, corr_gz);

        // Print: raw | corrected | g-units (accel/16384) | gyro_corr
        printf("%6d %6d %6d | %6d %6d %6d | %7.3f %7.3f %7.3f | %6d\n",
               accel_x, accel_y, accel_z,
               avg_x, avg_y, avg_z,
               avg_x/16384.0f, avg_y/16384.0f, avg_z/16384.0f,
               avg_gz);
        fflush(stdout);
        sleep(1);
    }

    close(fd);
    return 0;
}

