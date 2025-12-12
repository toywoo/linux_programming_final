#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#include "circular_queue.h"
#include "handler.h"

#define BUFF_SIZE 4096
#define SERVER_PORT 56768

CircularQueue c_q; // 클라이언트 정보 보관소
pthread_mutex_t access_lock = PTHREAD_MUTEX_INITIALIZER;

int is_s_close;

void shutdown_handler(int signo) {
    // 시그널을 받아 sigsuspend를 깨우기 위한 빈 핸들러
}

int main(void)
{
    char s_txtMsg[1024] = {0};
    int s_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t c_addr_size;
    
    char buffer[BUFF_SIZE] = {0};
    

    is_s_close = FALSE;

    init_queue(&c_q, sizeof(struct client_socket*), 4);

    s_sock = socket(AF_INET, SOCK_STREAM, 0);

    bzero(&server_addr, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    server_addr.sin_port = htons(SERVER_PORT);

    if(bind(s_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1)
    {
        perror("Failed to bind a socket ");
        exit(1);
    }

    listen(s_sock, 5);
    printf("Server listening on port %d\n", SERVER_PORT);

    // Signal handling setup
    struct sigaction act;
    sigset_t set_to_wait;
    sigset_t blocked_mask;

    // Block SIGINT so that all created threads inherit the signal mask
    sigemptyset(&blocked_mask);
    sigaddset(&blocked_mask, SIGINT);
    pthread_sigmask(SIG_BLOCK, &blocked_mask, NULL);

    // Set up signal handler
    sigemptyset(&act.sa_mask);
    sigaddset(&act.sa_mask, SIGINT);
    act.sa_flags = 0;
    act.sa_handler = shutdown_handler;
    sigaction(SIGINT, &act, NULL);

    // accept thread 생성
    pthread_t apt_tid;
    pthread_create(&apt_tid, NULL, accept_handler, (void*) &s_sock);

    pthread_t tid_input;
    pthread_create(&tid_input, NULL, input_handler, NULL);


    // set sigint wait
    sigfillset(&set_to_wait);
    sigdelset(&set_to_wait, SIGINT);
    sigsuspend(&set_to_wait);


    printf("\nStart Safe Close Server\n");
    

    // input thread 종료
    pthread_mutex_lock(&access_lock);
    is_s_close = TRUE;
    pthread_mutex_unlock(&access_lock);

    // input 스레드가 scanf에 블로킹되어 있다면 cancel이 필요함
    pthread_cancel(tid_input); 
    pthread_join(tid_input, NULL);
    
    // socket close
    close(s_sock);
    
    // accept thread 종료 & input이랑 같은 이유임
    pthread_cancel(apt_tid);
    pthread_join(apt_tid, NULL);
    
    // client recv thread 종료
    int q_len = c_q.len;
    for (int i = 0; i < q_len; i++) {
        if (is_empty(&c_q)) {
            break;
        }
        struct client_socket *t_s;
        t_s = dequeue(&c_q);
        t_s->is_close = TRUE;
        pthread_join(t_s->c_recv_tid, NULL);
        free(t_s);
    }
    
    // client send thread 종료는 대기만 하면 됨 recv thread 종료되면 자동으로 종료됨
    // 그리고 send thread 종료되면 자동으로 socket close와 msg_q 해제 됨
    for (int i = 0; i < q_len; i++) {
        if (is_empty(&c_q)) {
            break;
        }
        struct client_socket *t_s;
        t_s = dequeue(&c_q);
        pthread_join(t_s->c_send_tid, NULL);
        free(t_s);
    }

    // queue 해제
    free_queue(&c_q);

    printf("Success Safe Close Server\n");
    
    return 0;
}