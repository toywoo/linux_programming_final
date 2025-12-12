#ifndef CIRCULAR_QUEUE_H
#define CIRCULAR_QUEUE_H



#define TRUE 1
#define FALSE 0
#define ERROR -1

    typedef void* element;
    typedef int boolean;
    typedef struct __CircularQueue {
        int rear;
        int front;
        element *data;
        int max_len;
        int len;
    }CircularQueue;

    void enqueue(CircularQueue *q, element data);
    element dequeue(CircularQueue *q);
    void init_queue(CircularQueue *q, unsigned long size, int max_len);
    boolean is_full(CircularQueue *q);
    boolean is_empty(CircularQueue *q);
    void queue_print(CircularQueue q);
    void free_queue(CircularQueue *q);

#endif