/*
 * queue.h
 * -------
 * Array-based circular queue for Hybrid MLFQ scheduler.
 * Extends the Classic queue with SRTF and Priority dequeue operations.
 */

#ifndef QUEUE_H
#define QUEUE_H

#include "process.h"

typedef struct
{
    int items[MAX_PROCESSES]; /* Stores process indices */
    int front;
    int rear;
    int count; /* Current number of elements */
} Queue;

/* Initialize a queue to empty state */
void initQueue(Queue *q);

/* Check if queue is empty (returns 1 if empty, 0 otherwise) */
int isEmpty(Queue *q);

/* Add a process index to the rear of the queue */
void enqueue(Queue *q, int processIndex);

/* Remove and return a process index from the front (FIFO) */
int dequeue(Queue *q);

/*
 * SRTF dequeue: remove and return the process index with the
 * smallest remaining_time.  Increments *comparisons for each
 * comparison made while scanning.
 */
int dequeueSRTF(Queue *q, Process processes[], int *comparisons);

/*
 * Priority dequeue: remove and return the process index with the
 * smallest priority value (highest priority).  Increments
 * *comparisons for each comparison made while scanning.
 */
int dequeuePriority(Queue *q, Process processes[], int *comparisons);

/*
 * Peek: return the minimum remaining_time among all processes
 * currently in the queue, WITHOUT removing anything.
 * Returns -1 if the queue is empty.
 * Increments *comparisons per comparison.
 */
int peekMinRemaining(Queue *q, Process processes[], int *comparisons);

#endif /* QUEUE_H */
