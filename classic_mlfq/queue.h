/*
 * queue.h
 * -------
 * Array-based circular queue for storing process indices.
 * Used by the MLFQ scheduler to manage each priority level.
 */

#ifndef QUEUE_H
#define QUEUE_H

#include "process.h"

typedef struct {
    int items[MAX_PROCESSES]; /* Stores process indices */
    int front;
    int rear;
    int count;               /* Current number of elements */
} Queue;

/* Initialize a queue to empty state */
void initQueue(Queue *q);

/* Check if queue is empty (returns 1 if empty, 0 otherwise) */
int isEmpty(Queue *q);

/* Add a process index to the rear of the queue */
void enqueue(Queue *q, int processIndex);

/* Remove and return a process index from the front of the queue */
int dequeue(Queue *q);

#endif /* QUEUE_H */
