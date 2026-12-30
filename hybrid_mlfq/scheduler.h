/*
 * scheduler.h
 * -----------
 * Hybrid Multilevel Feedback Queue (MLFQ) Scheduler interface.
 *
 * Queue layout:
 *   Q1 — Round Robin   (quantum = 2)
 *   Q2 — SRTF          (fully preemptive, threshold = 8)
 *   Q3 — Priority       (non-preemptive, threshold = 16)
 *   Q4 — FCFS           (runs to completion)
 */

#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"

/*
 * Run the Hybrid MLFQ scheduling algorithm.
 *
 * Parameters:
 *   processes — array of Process structs (pre-filled with pid, arrival,
 *               burst, priority)
 *   n         — number of processes
 *   stats     — pointer to SchedulerStats; filled with overhead counters
 *
 * After return, each Process will have its completion_time, waiting_time,
 * turnaround_time, and response_time filled in.
 */
void runHybridMLFQ(Process processes[], int n, SchedulerStats *stats);

#endif /* SCHEDULER_H */
