#include <stdio.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <stdint.h>
#include <unistd.h>

#define SHARED_ADDR 0x00A2000000ULL
#define SIZE        0x1000

// Status values
#define EMPTY    0
#define REQUEST  1
#define RESPONSE 2

// Commands
#define CMD_ECHO      1
#define CMD_ADD_NUMS  2

typedef struct {
    volatile uint32_t status;   // 0=EMPTY, 1=REQUEST, 2=RESPONSE
    volatile uint32_t cmd_id;   // command ID
    volatile uint32_t args[4];  // arguments
    volatile uint32_t result;   // return value
} ipc_msg_t;

int main(void) {
    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (fd < 0) { perror("open"); return 1; }

    ipc_msg_t *msg = mmap(NULL, SIZE, PROT_READ | PROT_WRITE,
                          MAP_SHARED, fd, SHARED_ADDR);
    if (msg == MAP_FAILED) { perror("mmap"); close(fd); return 1; }

    printf("Linux IPC test started\n");

    // Reset status to EMPTY
    msg->status = EMPTY;
    printf("Linux: initial status=%u\n", msg->status);

    sleep(1); // give R5F time to boot

    // -------- First command: ECHO --------
    while (msg->status != EMPTY) usleep(100);

    msg->cmd_id = CMD_ECHO;
    msg->args[0] = 42;
    msg->status = REQUEST;
    printf("Linux: sent CMD_ECHO with arg0=42\n");

    while (msg->status != RESPONSE) usleep(100);
    printf("Linux: ECHO result=%u\n", msg->result);

    msg->status = EMPTY;

    // -------- Second command: ADD_NUMS --------
    while (msg->status != EMPTY) usleep(100);

    msg->cmd_id = CMD_ADD_NUMS;
    msg->args[0] = 10;
    msg->args[1] = 32;
    msg->status = REQUEST;
    printf("Linux: sent CMD_ADD_NUMS with args 10,32\n");

    while (msg->status != RESPONSE) usleep(100);
    printf("Linux: ADD_NUMS result=%u\n", msg->result);

    msg->status = EMPTY;

    munmap((void*)msg, SIZE);
    close(fd);
    return 0;
}

