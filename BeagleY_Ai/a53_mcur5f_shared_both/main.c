#include <stdio.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>

#define SHARED_ADDR 0x00A1000000ULL
#define SIZE        0x1000

volatile uint32_t *shared;

void send_message(const char *msg) {
    for (int i = 0; msg[i] != '\0'; i++) {
        shared[0] = (uint32_t)msg[i];  // put one char
        shared[1] = 1;                 // set flag

        // wait until R5F clears the flag
        while (shared[1] == 1) {
            usleep(100);
        }
    }
    // send null terminator
    shared[0] = 0;
    shared[1] = 1;
    while (shared[1] == 1) {
        usleep(100);
    }
}

void receive_message() {
    char buf[128];
    int idx = 0;

    while (1) {
        if (shared[3] == 1) {               // flag from R5F
            char c = (char)shared[2];
            shared[3] = 0;                  // clear flag

            if (c == 0) {                   // end of string
                buf[idx] = '\0';
                printf("Linux received: %s\n", buf);
                break;
            } else {
                if (idx < sizeof(buf) - 1) {
                    buf[idx++] = c;
                }
            }
        }
    }
}

int main(void) {
    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (fd < 0) { perror("open"); return 1; }

    shared = mmap(NULL, SIZE, PROT_READ | PROT_WRITE,
                  MAP_SHARED, fd, SHARED_ADDR);
    if (shared == MAP_FAILED) { perror("mmap"); close(fd); return 1; }

    printf("Linux: sending message to R5F...\n");
    send_message("Hello from A53!");

    printf("Linux: waiting for response...\n");
    receive_message();

    munmap((void*)shared, SIZE);
    close(fd);
    return 0;
}

