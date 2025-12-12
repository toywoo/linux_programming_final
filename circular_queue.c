#include <stdlib.h>
#include <stdio.h>

#include "circular_queue.h"


void init_queue(CircularQueue *q, unsigned long size, int max_len) {
	q->front = 0;
	q->rear = 0;
	q->data = (element*)malloc(size * max_len);
	q->max_len = max_len;
	q->len = 0;
}

void enqueue(CircularQueue *q, element data) {
	if (is_full(q)) {
		printf("\n포화 상태\n");
		return;
	}
	else {
		q->rear = (q->rear + 1) % (q->max_len);
		q->data[q->rear] = (element) data;
		q->len += 1;
	}
	return;
}

// after use this function, free data.
element dequeue(CircularQueue *q) {
	if (is_empty(q)) {
		printf("공백큐\n");
		return NULL;
	}
	q->front = (q->front + 1) % (q->max_len);
	q->len -= 1;
	return q->data[q->front];
}

int get_len(CircularQueue *q) {
	return q->len;
}

boolean is_empty(CircularQueue *q) {
	if (q->front == q->rear) return TRUE;
	else return FALSE;
}

boolean is_full(CircularQueue *q) {
	if (((q->rear + 1) % q->max_len) == q->front) return TRUE;
	else return FALSE;
}

void queue_print(CircularQueue q) {
	int i = q.front;
	if (is_empty(&q)) {
		printf("\n공백 큐\n");
		return;
	}

	do {
		i = (i + 1) % q.max_len;
		printf("%s | ", (char*)q.data[i]);
		if (i == q.rear) {
			break;
		}
	} while (i != q.front);
	printf("\n\n");
	return;
}

void free_queue(CircularQueue *q) {
	while (!is_empty(q)) {
		free(dequeue(q));
	}
	free(q->data);
}