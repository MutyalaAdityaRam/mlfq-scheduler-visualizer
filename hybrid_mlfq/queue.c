/*
 * queue.c
 * -------
 * Array-based circular queue implementation for Hybrid MLFQ.
 *
 * Standard FIFO operations (initQueue, isEmpty, enqueue, dequeue)
 * plus specialised dequeue routines for:
 *   - SRTF  (shortest remaining time)
 *   - Priority (lowest priority number)
 * and a non-destructive peek for SRTF preemption checks.
 */

#include "queue.h"

/* ================================================================ */
/* Standard FIFO operations                                         */
/* ================================================================ */

void initQueue(Queue *q)
{
    q->front = 0;
    q->rear = -1;
    q->count = 0;
}

int isEmpty(Queue *q)
{
    return (q->count == 0);
}

void enqueue(Queue *q, int processIndex)
{
    if (q->count >= MAX_PROCESSES)
        return; /* Queue full — safety guard */

    q->rear = (q->rear + 1) % MAX_PROCESSES;
    q->items[q->rear] = processIndex;
    q->count++;
}

int dequeue(Queue *q)
{
    if (isEmpty(q))
        return -1; /* Empty queue sentinel */

    int value = q->items[q->front];
    q->front = (q->front + 1) % MAX_PROCESSES;
    q->count--;
    return value;
}

/* ================================================================ */
/* Internal helper: remove the element at relative position `pos`   */
/* (0 = front) from the circular queue and compact.                 */
/* ================================================================ */
static void removeAt(Queue *q, int pos)
{
    /* Shift elements from pos+1 .. count-1 one position towards front */
    for (int i = pos; i < q->count - 1; i++)
    {
        int dst = (q->front + i) % MAX_PROCESSES;
        int src = (q->front + i + 1) % MAX_PROCESSES;
        q->items[dst] = q->items[src];
    }

    q->count--;

    if (q->count == 0)
    {
        q->front = 0;
        q->rear = -1;
    }
    else
    {
        q->rear = (q->front + q->count - 1) % MAX_PROCESSES;
    }
}

/* ================================================================ */
/* SRTF dequeue — extract the process with smallest remaining_time  */
/* ================================================================ */
int dequeueSRTF(Queue *q, Process processes[], int *comparisons)
{
    if (isEmpty(q))
        return -1;

    /* Start with front element as the best candidate */
    int best_pos = 0;
    int best_proc_idx = q->items[q->front];
    int best_rt = processes[best_proc_idx].remaining_time;

    /* Scan the rest of the queue */
    for (int i = 1; i < q->count; i++)
    {
        int actual = (q->front + i) % MAX_PROCESSES;
        int pidx = q->items[actual];
        (*comparisons)++;

        if (processes[pidx].remaining_time < best_rt)
        {
            best_rt = processes[pidx].remaining_time;
            best_proc_idx = pidx;
            best_pos = i;
        }
    }

    /* Remove the winner from the queue */
    removeAt(q, best_pos);
    return best_proc_idx;
}

/* ================================================================ */
/* Priority dequeue — extract the process with smallest priority    */
/* value (lower number = higher priority).                          */
/* ================================================================ */
int dequeuePriority(Queue *q, Process processes[], int *comparisons)
{
    if (isEmpty(q))
        return -1;

    int best_pos = 0;
    int best_proc_idx = q->items[q->front];
    int best_pri = processes[best_proc_idx].priority;

    for (int i = 1; i < q->count; i++)
    {
        int actual = (q->front + i) % MAX_PROCESSES;
        int pidx = q->items[actual];
        (*comparisons)++;

        if (processes[pidx].priority < best_pri)
        {
            best_pri = processes[pidx].priority;
            best_proc_idx = pidx;
            best_pos = i;
        }
    }

    removeAt(q, best_pos);
    return best_proc_idx;
}

/* ================================================================ */
/* Peek — minimum remaining_time in the queue (non-destructive).    */
/* Returns the minimum value, or -1 if the queue is empty.          */
/* ================================================================ */
int peekMinRemaining(Queue *q, Process processes[], int *comparisons)
{
    if (isEmpty(q))
        return -1;

    int min_rt = processes[q->items[q->front]].remaining_time;

    for (int i = 1; i < q->count; i++)
    {
        int actual = (q->front + i) % MAX_PROCESSES;
        int pidx = q->items[actual];
        (*comparisons)++;

        if (processes[pidx].remaining_time < min_rt)
            min_rt = processes[pidx].remaining_time;
    }

    return min_rt;
}
