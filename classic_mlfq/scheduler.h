/*
 * scheduler.h
 * -----------
 * Classic Multilevel Feedback Queue (MLFQ) Scheduler interface.
 *
 * Queue layout:
 *   Q1 — Round Robin (quantum = 2)
 *   Q2 — Round Robin (quantum = 4)
 *   Q3 — Round Robin (quantum = 8)
 *   Q4 — FCFS (runs to completion)
 */

#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"

/*
 * Run the Classic MLFQ scheduling algorithm.
 *
 * Parameters:
 *   processes — array of Process structs (pre-filled with pid, arrival, burst)
 *   n         — number of processes
 *   stats     — pointer to SchedulerStats; filled with overhead counters
 *
 * After return, each Process will have its completion_time, waiting_time,
 * turnaround_time, and response_time filled in.
 */
void runClassicMLFQ(Process processes[], int n, SchedulerStats *stats);

#endif /* SCHEDULER_H */
