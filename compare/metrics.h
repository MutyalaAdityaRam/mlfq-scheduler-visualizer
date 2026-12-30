/*
 * metrics.h
 * ---------
 * Unified metrics for the Comparison module.
 * Provides per-scheduler output and a side-by-side comparison summary.
 */

#ifndef METRICS_H
#define METRICS_H

#include "process.h"

/* Scheduler type constants */
#define SCHED_CLASSIC 0
#define SCHED_HYBRID 1

/*
 * Print full scheduling results + analysis report for one scheduler.
 *   type: SCHED_CLASSIC or SCHED_HYBRID
 */
void calculateMetrics(Process processes[], int n, int total_time,
                      const SchedulerStats *stats, double exec_secs,
                      int type);

/* Print Gantt chart for one scheduler run */
void printGanttChart(const SchedulerStats *stats, int type);

/* Print per-process queue time table */
void printQueueTimePerProcess(Process processes[], int n, int type);

/* Print total CPU ticks per queue */
void printQueueCPUDistribution(const SchedulerStats *stats, int type);

/*
 * Side-by-side comparison summary of both schedulers.
 */
void printComparisonSummary(Process classic_procs[], Process hybrid_procs[],
                            int n,
                            const SchedulerStats *classic_stats,
                            const SchedulerStats *hybrid_stats,
                            int classic_total_time, int hybrid_total_time,
                            double classic_wall, double hybrid_wall);

#endif /* METRICS_H */
