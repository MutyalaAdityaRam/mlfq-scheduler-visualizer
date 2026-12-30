/*
 * metrics.h
 * ---------
 * Performance metrics computation and display for the MLFQ scheduler.
 */

#ifndef METRICS_H
#define METRICS_H

#include "process.h"

/*
 * Compute derived metrics and print a formatted results table,
 * followed by a full Scheduler Analysis Report.
 *
 * Parameters:
 *   processes  — array with scheduling results already filled in
 *   n          — number of processes
 *   total_time — total elapsed simulation time (clock ticks)
 *   stats      — pointer to SchedulerStats populated by the scheduler
 *   exec_secs  — wall-clock program execution time in seconds
 */
void calculateMetrics(Process processes[], int n, int total_time,
                      const SchedulerStats *stats, double exec_secs);

/* Print the Gantt chart from recorded timeline data */
void printGanttChart(const SchedulerStats *stats);

/* Print per-process time spent in each queue */
void printQueueTimePerProcess(Process processes[], int n);

/* Print total CPU time consumed by each queue */
void printQueueCPUDistribution(const SchedulerStats *stats);

#endif /* METRICS_H */
