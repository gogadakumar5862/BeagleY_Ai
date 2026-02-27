#include <stdio.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <stdint.h>


#define SHARED_ADDR 0x00A2000000
#define SIZE 0x1000

int main() {
    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    volatile uint32_t *shared = mmap(NULL, SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, SHARED_ADDR);

    shared[0] = 'i'; // Message
    shared[1] = 1;          // Set flag to notify R5F

    printf("Message sent!\n");
    munmap((void*)shared, SIZE);
    close(fd);
    return 0;
}

