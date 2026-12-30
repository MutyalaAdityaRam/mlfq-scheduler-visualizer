/*
 * queue.c
 * -------
 * Implementation of array-based circular queue.
 * Supports enqueue, dequeue, isEmpty operations.
 */

#include "queue.h"

/* Initialize queue: reset front, rear, and count */
void initQueue(Queue *q) {
    q->front = 0;
    q->rear  = -1;
    q->count = 0;
}

/* Returns 1 if the queue has no elements, 0 otherwise */
int isEmpty(Queue *q) {
    return (q->count == 0);
}

/* Insert process index at the rear of the circular queue */
void enqueue(Queue *q, int processIndex) {
    if (q->count >= MAX_PROCESSES) {
        return; /* Queue full — safety guard */
    }
    q->rear = (q->rear + 1) % MAX_PROCESSES;
    q->items[q->rear] = processIndex;
    q->count++;
}

/* Remove and return the process index at the front */
int dequeue(Queue *q) {
    if (isEmpty(q)) {
        return -1; /* Empty queue sentinel */
    }
    int value = q->items[q->front];
    q->front = (q->front + 1) % MAX_PROCESSES;
    q->count--;
    return value;
}
