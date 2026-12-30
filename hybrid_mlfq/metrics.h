/*
 * metrics.h
 * ---------
 * Performance metrics computation and display for the Hybrid MLFQ scheduler.
 * Identical interface to Classic MLFQ for direct comparison.
 */

#ifndef METRICS_H
#define METRICS_H

#include "process.h"

/*
 * Compute derived metrics and print a formatted results table,
 * followed by a full Scheduler Analysis Report.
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
