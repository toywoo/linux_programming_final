#ifndef HANDLER_H
#define HANDLER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#include "circular_queue.h"

#define BUFF_SIZE 4096

extern pthread_mutex_t access_lock;

struct client_socket {
    int c_fd;
    struct sockaddr_in c_addr;
    int is_close;
    pthread_t c_send_tid;
    pthread_t c_recv_tid;
    CircularQueue c_msg_q;
};

void *accept_handler(void *arg);
void *msg_recv_handler(void *arg);
void *msg_send_handler(void *arg);
void *msg_print_handler(void *arg);
void *input_handler(void *arg);

#endif
