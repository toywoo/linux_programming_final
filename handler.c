#include "handler.h"
#include "circular_queue.h"
#include <pthread.h>

extern CircularQueue c_q;
extern int is_s_close;

void *accept_handler(void *arg) {
    int s_sock = *(int*)arg;
    socklen_t c_addr_len = sizeof(struct sockaddr);
    struct client_socket tmp;


    while (1) {
        tmp.c_fd = accept(s_sock, (struct sockaddr *)&tmp.c_addr, &c_addr_len);
        struct client_socket *c = (struct client_socket*)malloc(sizeof(struct client_socket));
        c->c_fd = tmp.c_fd;
        c->c_addr = tmp.c_addr;
        c->is_close = FALSE;
        init_queue(&c->c_msg_q, sizeof(char*), 10);
        pthread_create(&c->c_recv_tid, NULL, msg_recv_handler, (void*) c);
        pthread_create(&c->c_send_tid, NULL, msg_send_handler, (void*) c);

        if (is_full(&c_q)) {
            printf("[server] 클라이언트를 더 이상 받을 수 없습니다.");
            continue;
        }
        
        pthread_mutex_lock(&access_lock);
        enqueue(&c_q, c);
        pthread_mutex_unlock(&access_lock);

        printf("New client connected: %s:%u\n", inet_ntoa(c->c_addr.sin_addr), c->c_addr.sin_port);

        pthread_mutex_lock(&access_lock);
        if (is_s_close) {
            break;
        }
        pthread_mutex_unlock(&access_lock);
    } 

    return NULL;
}


// 서버에서 받은 클라이언트의 메세지를 발신자를 제외한 모든 클라이언트의 메세지 큐에 입력해주는 핸들러
void *msg_recv_handler(void *arg) {


    char buffer[BUFF_SIZE] = {0};
    struct client_socket *c = (struct client_socket *)arg;
    char checkExit[BUFF_SIZE];
    char *saveptr, *p_checkExit;

    while(1) {
        int recv_len = recv(c->c_fd, buffer, BUFF_SIZE - 1, 0);

        if (recv_len == -1) {
            perror("Failed to receive a message");
            break;
        } else if (recv_len == 0) { // 클라이언트 연결 종료 확인
            printf("Client disconnected\n");
            break;
        }
        buffer[recv_len] = '\0';

        strcpy(checkExit, buffer);
        p_checkExit = strtok_r(checkExit, " ", &saveptr); // 별명 날려버리기
        p_checkExit = strtok_r(NULL, " ", &saveptr);

        if (p_checkExit != NULL && strcmp(p_checkExit, "exit") == 0) {
            printf("Client leaved: %d\n", c->c_fd);
            break;
        }

        printf("[Received message from client] %s\n", buffer);


        pthread_mutex_lock(&access_lock); // queue는 공유자원이라서 동기화 문제 일어남
        int q_len = c_q.len;
        for (int i = 0; i < q_len; i++) {
            struct client_socket *t_s;
            t_s = dequeue(&c_q);
            
            if (c->c_fd != t_s->c_fd) {
                char *to_c_msg = (char*) malloc(sizeof(char) * (strlen(buffer) + 1));

                strcpy(to_c_msg, buffer);
                enqueue(&t_s->c_msg_q, to_c_msg);
            }
            enqueue(&c_q, t_s);
        }
        pthread_mutex_unlock(&access_lock);

        

        pthread_mutex_lock(&access_lock);
        if (c->is_close) {
            break;
        }
        pthread_mutex_unlock(&access_lock);
    }

    c->is_close = TRUE;
    
    return NULL;
}

// 본인 클라이언트 메세지 큐에 있는 메세지들을 본인 클라이언트에 보내는 함수 
// 그리고 소켓이 닫혔을 때 큐를 해제하는 함수
void *msg_send_handler(void *arg) {


    struct client_socket *c = (struct client_socket *)arg;
    char *msg;


    while (1) {
        pthread_mutex_lock(&access_lock);

        if (c->is_close) {
            pthread_mutex_unlock(&access_lock);
            break;
        }

        if (is_empty(&c->c_msg_q)) {
            pthread_mutex_unlock(&access_lock);
            continue;
        }

        msg = dequeue(&c->c_msg_q);
        pthread_mutex_unlock(&access_lock);

        if (msg == NULL) {
            perror("Failed to dequeue a message");
            return NULL;
        }

        send(c->c_fd, msg, strlen(msg), 0);
        free(msg);
    }

    close(c->c_fd); // 클라이언트 소켓 닫기
    free_queue(&c->c_msg_q); 

    pthread_mutex_lock(&access_lock); // c_q에서 클라이언트 정보 제거
    int q_len = c_q.len;
    for (int i = 0; i < q_len; i++) {
        struct client_socket *t_s;
        t_s = dequeue(&c_q);
        if (c->c_fd == t_s->c_fd) {
            free(t_s);
            break;
        }
        enqueue(&c_q, t_s);
    }       
    pthread_mutex_unlock(&access_lock);

    return NULL;
}

void *input_handler(void *arg) {


    char s_txtMsg[1024] = {0};
    while (1) {
        if (fgets(s_txtMsg, sizeof(s_txtMsg), stdin) == NULL) {
            break;
        }
        s_txtMsg[strcspn(s_txtMsg, "\n")] = '\0';

        pthread_mutex_lock(&access_lock);

        int q_len = c_q.len;
        struct client_socket *t_c;
        for (int i = 0; i < q_len; i++) {
            t_c = dequeue(&c_q);

            char *c_msg = (char*)malloc(sizeof(char) * (strlen(s_txtMsg) + 1));
            strcpy(c_msg, s_txtMsg);
            enqueue(&t_c->c_msg_q, c_msg);
            
            enqueue(&c_q, t_c);
        }
        
        if (is_s_close) {
            break;
        }
        pthread_mutex_unlock(&access_lock);
    }
    
    return NULL;
}