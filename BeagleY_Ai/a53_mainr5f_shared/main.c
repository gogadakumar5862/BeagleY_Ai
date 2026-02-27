#include <stdio.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>

#define SHARED_ADDR 0x00A2000000ULL
#define SIZE        0x1000

volatile uint32_t *shared;

int main(void) {
    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (fd < 0) { perror("open"); return 1; }

    shared = mmap(NULL, SIZE, PROT_READ | PROT_WRITE,
                  MAP_SHARED, fd, SHARED_ADDR);
    if (shared == MAP_FAILED) { perror("mmap"); close(fd); return 1; }

    const char *msg = "Hello from A53!";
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

    printf("Message sent character by character!\n");

    munmap((void*)shared, SIZE);
    close(fd);
    return 0;
}

