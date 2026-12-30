/*
 * scheduler.h
 * -----------
 * Declares both Classic and Hybrid MLFQ scheduler entry points
 * for the Comparison module.
 */

#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"

/*
 * Classic MLFQ:  Q1(RR q=2), Q2(RR q=4), Q3(RR q=8), Q4(FCFS)
 */
void runClassicMLFQ(Process processes[], int n, SchedulerStats *stats);

/*
 * Hybrid MLFQ:   Q1(RR q=2), Q2(SRTF), Q3(Priority), Q4(FCFS)
 */
void runHybridMLFQ(Process processes[], int n, SchedulerStats *stats);

#endif /* SCHEDULER_H */
