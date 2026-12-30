/*
 * queue.h
 * -------
 * Array-based circular queue for the Comparison module.
 * Superset: includes FIFO + SRTF + Priority dequeue operations.
 */

#ifndef QUEUE_H
#define QUEUE_H

#include "process.h"

typedef struct
{
    int items[MAX_PROCESSES];
    int front;
    int rear;
    int count;
} Queue;

void initQueue(Queue *q);
int isEmpty(Queue *q);
void enqueue(Queue *q, int processIndex);
int dequeue(Queue *q);

/* SRTF dequeue: remove process with smallest remaining_time */
int dequeueSRTF(Queue *q, Process processes[], int *comparisons);

/* Priority dequeue: remove process with smallest priority value */
int dequeuePriority(Queue *q, Process processes[], int *comparisons);

/* Peek: min remaining_time in queue (non-destructive) */
int peekMinRemaining(Queue *q, Process processes[], int *comparisons);

#endif /* QUEUE_H */
