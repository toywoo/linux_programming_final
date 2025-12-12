#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define BUFF_SIZE 4096
#define SERVER_PORT 56768

void *recv_handler(void *arg) {
    int s_sock = *(int*)arg;
    char buffer[BUFF_SIZE] = {0};
    while (1) {
        int recv_len = recv(s_sock, buffer, BUFF_SIZE, 0);
        if (recv_len == -1) {
            perror("Failed to receive data");
            break;
        }
        buffer[recv_len] = '\0';
        printf("%s\n", buffer);
    }
    return NULL;
}

int main(int argc, char *argv[]) 
{
    int s_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t c_addr_size;
    
    if (argc < 2) {
        printf("Usage: %s <name>\n", argv[0]);
        exit(1);
    }
    char *name = argv[1];

    char buffer[BUFF_SIZE] = {0};
    char msg[1024];

    s_sock = socket(AF_INET, SOCK_STREAM, 0);
    
    bzero(&server_addr, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    server_addr.sin_port = htons(SERVER_PORT);


    if (connect(s_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("Failed to connect to the server");
        exit(1);
    }

    pthread_t recv_tid;
    pthread_create(&recv_tid, NULL, recv_handler, (void*) &s_sock);

    while (1) {
        if (fgets(msg, sizeof(msg), stdin) == NULL) {
            break;
        }
        msg[strcspn(msg, "\n")] = '\0';
        
        printf("%s: %s\n", name, msg);
        
        sprintf(buffer, "%s: %s", name, msg);
        send(s_sock, buffer, strlen(buffer), 0);

        if (strcmp(msg, "exit") == 0) {
            break;
        }
    }

    // recv thread 종료
    pthread_cancel(recv_tid);
    pthread_join(recv_tid, NULL);

    // socket close
    close(s_sock);

    return 0;
}