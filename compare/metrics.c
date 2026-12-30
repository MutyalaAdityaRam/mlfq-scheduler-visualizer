/*
 * metrics.c
 * ---------
 * Unified metrics module for the Comparison program.
 *
 * Uses a `type` flag (SCHED_CLASSIC / SCHED_HYBRID) to adjust
 * titles, column headers, and queue labels so both schedulers
 * share one code path.
 *
 * Also provides printComparisonSummary() for side-by-side output.
 */

#include <stdio.h>
#include <string.h>
#include "metrics.h"

/* ---- ANSI colour codes ---- */
#define COLOR_Q1 "\033[32m" /* Green  — Q1  */
#define COLOR_Q2 "\033[33m" /* Yellow — Q2  */
#define COLOR_Q3 "\033[34m" /* Blue   — Q3  */
#define COLOR_Q4 "\033[31m" /* Red    — Q4  */
#define COLOR_RESET "\033[0m"
#define COLOR_BOLD "\033[1m"
#define COLOR_GREEN "\033[32m"
#define COLOR_CYAN "\033[36m"

static const char *qcolor[] = {COLOR_Q1, COLOR_Q2, COLOR_Q3, COLOR_Q4};

/* ============================================================== */
/*               Per-scheduler full results                       */
/* ============================================================== */
void calculateMetrics(Process processes[], int n, int total_time,
                      const SchedulerStats *stats, double exec_secs,
                      int type)
{
    float total_wt = 0, total_tat = 0, total_rt = 0;
    int total_burst = 0;

    for (int i = 0; i < n; i++)
    {
        total_wt += processes[i].waiting_time;
        total_tat += processes[i].turnaround_time;
        total_rt += processes[i].response_time;
        total_burst += processes[i].burst_time;
    }

    const char *title = (type == SCHED_CLASSIC)
                            ? "Classic MLFQ Scheduling Results"
                            : "Hybrid MLFQ Scheduling Results";

    /* ---- Header ---- */
    printf("\n");
    printf("==============================================================\n");
    printf("             %s\n", title);
    printf("==============================================================\n\n");

    /* ---- Per-process table ---- */
    if (type == SCHED_HYBRID)
    {
        printf(" PID |  AT  |  BT  | PRI  |  CT  |  WT  | TAT  |  RT\n");
        printf("-----+------+------+------+------+------+------+------\n");
        for (int i = 0; i < n; i++)
        {
            printf(" P%-2d | %4d | %4d | %4d | %4d | %4d | %4d | %4d\n",
                   processes[i].pid,
                   processes[i].arrival_time,
                   processes[i].burst_time,
                   processes[i].priority,
                   processes[i].completion_time,
                   processes[i].waiting_time,
                   processes[i].turnaround_time,
                   processes[i].response_time);
        }
        printf("-----+------+------+------+------+------+------+------\n\n");
    }
    else
    {
        printf(" PID |  AT  |  BT  |  CT  |  WT  | TAT  |  RT\n");
        printf("-----+------+------+------+------+------+------\n");
        for (int i = 0; i < n; i++)
        {
            printf(" P%-2d | %4d | %4d | %4d | %4d | %4d | %4d\n",
                   processes[i].pid,
                   processes[i].arrival_time,
                   processes[i].burst_time,
                   processes[i].completion_time,
                   processes[i].waiting_time,
                   processes[i].turnaround_time,
                   processes[i].response_time);
        }
        printf("-----+------+------+------+------+------+------\n\n");
    }

    /* ---- Averages ---- */
    float avg_wt = total_wt / n;
    float avg_tat = total_tat / n;
    float avg_rt = total_rt / n;

    printf(" Average Waiting Time       = %.2f\n", avg_wt);
    printf(" Average Turnaround Time    = %.2f\n", avg_tat);
    printf(" Average Response Time      = %.2f\n", avg_rt);

    float throughput = 0, cpu_util = 0;
    if (total_time > 0)
    {
        throughput = (float)n / total_time;
        cpu_util = ((float)total_burst / total_time) * 100.0f;
    }

    printf("\n Throughput                 = %.4f processes/unit time\n", throughput);
    printf(" CPU Utilization            = %.2f%%\n", cpu_util);
    printf(" Total Simulation Time      = %d\n", total_time);
    printf("==============================================================\n");

    /* ============================================================== */
    /* SCHEDULER ANALYSIS REPORT                                      */
    /* ============================================================== */
    printf("\n");
    printf("==================================================\n");
    printf("          SCHEDULER ANALYSIS REPORT\n");
    printf("==================================================\n");

    printf("\n--- Scheduler Overhead Metrics ---\n");
    printf(" Total Scheduler Decisions       : %d\n", stats->scheduler_decisions);
    printf(" Total Context Switches          : %d\n", stats->total_context_switches);
    printf(" Total Queue Demotions           : %d\n", stats->queue_switches);
    if (type == SCHED_CLASSIC)
        printf(" Total Comparisons (Classic ~0)  : %d\n", stats->comparison_count);
    else
        printf(" Total Comparisons (SRTF+Pri)    : %d\n", stats->comparison_count);

    /* ---- Queue Usage Per Process ---- */
    printf("\n--- Queue Usage Per Process ---\n");
    if (type == SCHED_HYBRID)
    {
        printf(" PID | Q1(RR) | Q2(SRTF) | Q3(Pri) | Q4(FCFS) | Total Runs\n");
        printf("-----+--------+----------+---------+----------+-----------\n");
        for (int i = 0; i < n; i++)
        {
            printf(" P%-2d | %6d | %8d | %7d | %8d | %9d\n",
                   processes[i].pid,
                   processes[i].queue_usage_count[0],
                   processes[i].queue_usage_count[1],
                   processes[i].queue_usage_count[2],
                   processes[i].queue_usage_count[3],
                   processes[i].total_executions);
        }
        printf("-----+--------+----------+---------+----------+-----------\n");
    }
    else
    {
        printf(" PID |  Q1  |  Q2  |  Q3  |  Q4  | Total Runs\n");
        printf("-----+------+------+------+------+-----------\n");
        for (int i = 0; i < n; i++)
        {
            printf(" P%-2d | %4d | %4d | %4d | %4d | %9d\n",
                   processes[i].pid,
                   processes[i].queue_usage_count[0],
                   processes[i].queue_usage_count[1],
                   processes[i].queue_usage_count[2],
                   processes[i].queue_usage_count[3],
                   processes[i].total_executions);
        }
        printf("-----+------+------+------+------+-----------\n");
    }

    /* ---- Code Complexity Indicators ---- */
    printf("\n--- Code Complexity Indicators ---\n");
    printf(" Total Scheduler Decisions       : %d\n", stats->scheduler_decisions);
    if (type == SCHED_CLASSIC)
        printf(" Total Conditional Checks (est.) : %d\n", stats->scheduler_decisions);
    else
        printf(" Total Conditional Checks (est.) : %d\n",
               stats->scheduler_decisions + stats->comparison_count);
    printf(" Total Loops Executed            : %d\n", stats->main_loop_iterations);

    /* ---- CPU Utilization ---- */
    printf("\n--- CPU Utilization ---\n");
    printf(" Total Busy Time                 : %d ticks\n", stats->total_busy_time);
    printf(" Total Simulation Time           : %d ticks\n", total_time);
    if (total_time > 0)
    {
        printf(" CPU Utilization                 : %.2f%%\n",
               ((float)stats->total_busy_time / total_time) * 100.0f);
    }

    /* ---- Per-process queue time ---- */
    printQueueTimePerProcess(processes, n, type);

    /* ---- CPU time per queue ---- */
    printQueueCPUDistribution(stats, type);

    /* ---- Gantt chart ---- */
    printGanttChart(stats, type);

    /* ---- Program execution time ---- */
    printf("\n--- Program Execution Time ---\n");
    printf(" Wall-clock Time                 : %.6f seconds\n", exec_secs);

    printf("\n==================================================\n");
}

/* ============================================================== */
/* Per-process queue time table                                    */
/* ============================================================== */
void printQueueTimePerProcess(Process processes[], int n, int type)
{
    printf("\n---------- Time Spent in Each Queue ----------\n");
    if (type == SCHED_HYBRID)
    {
        printf(" PID | Q1(RR) | Q2(SRTF) | Q3(Pri) | Q4(FCFS) | Total\n");
        printf("-----+--------+----------+---------+----------+------\n");
        for (int i = 0; i < n; i++)
        {
            int total = 0;
            for (int q = 0; q < NUM_QUEUES; q++)
                total += processes[i].queue_time[q];
            printf(" P%-2d | %6d | %8d | %7d | %8d | %4d\n",
                   processes[i].pid,
                   processes[i].queue_time[0],
                   processes[i].queue_time[1],
                   processes[i].queue_time[2],
                   processes[i].queue_time[3],
                   total);
        }
        printf("-----+--------+----------+---------+----------+------\n");
    }
    else
    {
        printf(" PID | Q1_time | Q2_time | Q3_time | Q4_time | Total\n");
        printf("-----+---------+---------+---------+---------+------\n");
        for (int i = 0; i < n; i++)
        {
            int total = 0;
            for (int q = 0; q < NUM_QUEUES; q++)
                total += processes[i].queue_time[q];
            printf(" P%-2d | %7d | %7d | %7d | %7d | %4d\n",
                   processes[i].pid,
                   processes[i].queue_time[0],
                   processes[i].queue_time[1],
                   processes[i].queue_time[2],
                   processes[i].queue_time[3],
                   total);
        }
        printf("-----+---------+---------+---------+---------+------\n");
    }
}

/* ============================================================== */
/* CPU ticks per queue                                              */
/* ============================================================== */
void printQueueCPUDistribution(const SchedulerStats *stats, int type)
{
    printf("\n------- CPU Time Used by Each Queue -------\n");
    if (type == SCHED_HYBRID)
    {
        printf(" Q1 (RR)   CPU Time : %d ticks\n", stats->queue_cpu_time[0]);
        printf(" Q2 (SRTF) CPU Time : %d ticks\n", stats->queue_cpu_time[1]);
        printf(" Q3 (Pri)  CPU Time : %d ticks\n", stats->queue_cpu_time[2]);
        printf(" Q4 (FCFS) CPU Time : %d ticks\n", stats->queue_cpu_time[3]);
    }
    else
    {
        printf(" Q1 CPU Time : %d ticks\n", stats->queue_cpu_time[0]);
        printf(" Q2 CPU Time : %d ticks\n", stats->queue_cpu_time[1]);
        printf(" Q3 CPU Time : %d ticks\n", stats->queue_cpu_time[2]);
        printf(" Q4 CPU Time : %d ticks\n", stats->queue_cpu_time[3]);
    }
    int total_q = 0;
    for (int q = 0; q < NUM_QUEUES; q++)
        total_q += stats->queue_cpu_time[q];
    printf(" Total       : %d ticks\n", total_q);
}

/* ============================================================== */
/* Multi-row colour-coded Gantt chart                              */
/* ============================================================== */
#define BLOCK_WIDTH 8
#define MAX_BLOCKS_PER_ROW 10

void printGanttChart(const SchedulerStats *stats, int type)
{
    int cnt = stats->gantt.count;
    if (cnt == 0)
    {
        printf("\n(No Gantt data recorded)\n");
        return;
    }

    printf("\n---------------- GANTT CHART ----------------\n\n");

    /* ASCII legend */
    printf(" Legend: ");
    if (type == SCHED_CLASSIC)
    {
        printf("%sQ1(RR q=%d)%s | ", COLOR_Q1, Q1_QUANTUM, COLOR_RESET);
        printf("%sQ2(RR q=%d)%s | ", COLOR_Q2, Q2_QUANTUM, COLOR_RESET);
        printf("%sQ3(RR q=%d)%s | ", COLOR_Q3, Q3_QUANTUM, COLOR_RESET);
        printf("%sQ4(FCFS)%s\n\n", COLOR_Q4, COLOR_RESET);
    }
    else
    {
        printf("%sQ1(RR q=%d)%s | ", COLOR_Q1, Q1_QUANTUM, COLOR_RESET);
        printf("%sQ2(SRTF)%s | ", COLOR_Q2, COLOR_RESET);
        printf("%sQ3(Priority)%s | ", COLOR_Q3, COLOR_RESET);
        printf("%sQ4(FCFS)%s\n\n", COLOR_Q4, COLOR_RESET);
    }

    for (int start = 0; start < cnt; start += MAX_BLOCKS_PER_ROW)
    {
        int end = start + MAX_BLOCKS_PER_ROW;
        if (end > cnt)
            end = cnt;

        /* Top border */
        printf(" ");
        for (int i = start; i < end; i++)
        {
            int q = stats->gantt.entries[i].queue;
            printf("%s", qcolor[q]);
            for (int c = 0; c < BLOCK_WIDTH; c++)
                printf("-");
            printf("%s", COLOR_RESET);
        }
        printf("\n");

        /* Process blocks */
        printf(" ");
        for (int i = start; i < end; i++)
        {
            int q = stats->gantt.entries[i].queue;
            char label[32];
            sprintf(label, "P%d(Q%d)", stats->gantt.entries[i].pid, q + 1);
            printf("%s|%-*s%s", qcolor[q], BLOCK_WIDTH - 1, label, COLOR_RESET);
        }
        printf("|\n");

        /* Bottom border */
        printf(" ");
        for (int i = start; i < end; i++)
        {
            int q = stats->gantt.entries[i].queue;
            printf("%s", qcolor[q]);
            for (int c = 0; c < BLOCK_WIDTH; c++)
                printf("-");
            printf("%s", COLOR_RESET);
        }
        printf("\n");

        /* Timeline numbers */
        printf(" ");
        for (int i = start; i < end; i++)
            printf("%-*d", BLOCK_WIDTH, stats->gantt.entries[i].start);
        printf("%d\n\n", stats->gantt.entries[end - 1].end);
    }
}

/* ============================================================== */
/* Side-by-side COMPARISON SUMMARY                                 */
/* ============================================================== */
void printComparisonSummary(Process classic_procs[], Process hybrid_procs[],
                            int n,
                            const SchedulerStats *cs, const SchedulerStats *hs,
                            int c_time, int h_time,
                            double c_wall, double h_wall)
{
    /* Compute averages for both */
    float c_wt = 0, c_tat = 0, c_rt = 0;
    float h_wt = 0, h_tat = 0, h_rt = 0;
    int c_burst = 0, h_burst = 0;

    for (int i = 0; i < n; i++)
    {
        c_wt += classic_procs[i].waiting_time;
        c_tat += classic_procs[i].turnaround_time;
        c_rt += classic_procs[i].response_time;
        c_burst += classic_procs[i].burst_time;

        h_wt += hybrid_procs[i].waiting_time;
        h_tat += hybrid_procs[i].turnaround_time;
        h_rt += hybrid_procs[i].response_time;
        h_burst += hybrid_procs[i].burst_time;
    }

    float c_awt = c_wt / n, c_atat = c_tat / n, c_art = c_rt / n;
    float h_awt = h_wt / n, h_atat = h_tat / n, h_art = h_rt / n;

    float c_tp = (c_time > 0) ? (float)n / c_time : 0;
    float h_tp = (h_time > 0) ? (float)n / h_time : 0;

    float c_util = (c_time > 0) ? ((float)c_burst / c_time) * 100.0f : 0;
    float h_util = (h_time > 0) ? ((float)h_burst / h_time) * 100.0f : 0;

    printf("\n");
    printf("%s", COLOR_BOLD);
    printf("================================================================\n");
    printf("                   COMPARISON SUMMARY\n");
    printf("            Classic MLFQ  vs  Hybrid MLFQ\n");
    printf("================================================================%s\n", COLOR_RESET);

    printf("\n");
    printf(" %-30s | %12s | %12s\n", "Metric", "Classic", "Hybrid");
    printf(" ------------------------------+--------------+--------------\n");

    printf(" %-30s | %12.2f | %12.2f\n", "Avg Waiting Time", c_awt, h_awt);
    printf(" %-30s | %12.2f | %12.2f\n", "Avg Turnaround Time", c_atat, h_atat);
    printf(" %-30s | %12.2f | %12.2f\n", "Avg Response Time", c_art, h_art);
    printf(" ------------------------------+--------------+--------------\n");

    printf(" %-30s | %12.4f | %12.4f\n", "Throughput (proc/tick)", c_tp, h_tp);
    printf(" %-30s | %11.2f%% | %11.2f%%\n", "CPU Utilization", c_util, h_util);
    printf(" %-30s | %12d | %12d\n", "Total Simulation Time", c_time, h_time);
    printf(" ------------------------------+--------------+--------------\n");

    printf(" %-30s | %12d | %12d\n", "Scheduler Decisions", cs->scheduler_decisions, hs->scheduler_decisions);
    printf(" %-30s | %12d | %12d\n", "Context Switches", cs->total_context_switches, hs->total_context_switches);
    printf(" %-30s | %12d | %12d\n", "Queue Demotions", cs->queue_switches, hs->queue_switches);
    printf(" %-30s | %12d | %12d\n", "Comparisons", cs->comparison_count, hs->comparison_count);
    printf(" %-30s | %12d | %12d\n", "Main Loop Iterations", cs->main_loop_iterations, hs->main_loop_iterations);
    printf(" ------------------------------+--------------+--------------\n");

    printf(" %-30s | %12.6f | %12.6f\n", "Wall-clock Time (sec)", c_wall, h_wall);
    printf(" ------------------------------+--------------+--------------\n");

    /* ---- Per-queue CPU time comparison ---- */
    printf("\n %-30s | %12s | %12s\n", "Queue CPU Time (ticks)", "Classic", "Hybrid");
    printf(" ------------------------------+--------------+--------------\n");
    const char *c_labels[] = {"Q1 (RR q=2)", "Q2 (RR q=4)", "Q3 (RR q=8)", "Q4 (FCFS)"};
    const char *h_labels[] = {"Q1 (RR q=2)", "Q2 (SRTF)", "Q3 (Priority)", "Q4 (FCFS)"};
    for (int q = 0; q < NUM_QUEUES; q++)
    {
        char label[64];
        sprintf(label, "%s / %s", c_labels[q], h_labels[q]);
        printf(" %-30s | %12d | %12d\n", label,
               cs->queue_cpu_time[q], hs->queue_cpu_time[q]);
    }
    printf(" ------------------------------+--------------+--------------\n");

    /* ---- Winners ---- */
    printf("\n%s --- Winners ---%s\n", COLOR_BOLD, COLOR_RESET);

    printf(" Lower Avg Waiting Time    : %s%s%s",
           COLOR_GREEN,
           (c_awt < h_awt) ? "Classic" : (h_awt < c_awt) ? "Hybrid"
                                                         : "Tie",
           COLOR_RESET);
    printf("  (%.2f vs %.2f)\n", c_awt, h_awt);

    printf(" Lower Avg Turnaround Time : %s%s%s",
           COLOR_GREEN,
           (c_atat < h_atat) ? "Classic" : (h_atat < c_atat) ? "Hybrid"
                                                             : "Tie",
           COLOR_RESET);
    printf("  (%.2f vs %.2f)\n", c_atat, h_atat);

    printf(" Lower Avg Response Time   : %s%s%s",
           COLOR_GREEN,
           (c_art < h_art) ? "Classic" : (h_art < c_art) ? "Hybrid"
                                                         : "Tie",
           COLOR_RESET);
    printf("  (%.2f vs %.2f)\n", c_art, h_art);

    printf(" Higher Throughput          : %s%s%s",
           COLOR_GREEN,
           (c_tp > h_tp) ? "Classic" : (h_tp > c_tp) ? "Hybrid"
                                                     : "Tie",
           COLOR_RESET);
    printf("  (%.4f vs %.4f)\n", c_tp, h_tp);

    printf(" Fewer Context Switches    : %s%s%s",
           COLOR_GREEN,
           (cs->total_context_switches < hs->total_context_switches) ? "Classic" : (hs->total_context_switches < cs->total_context_switches) ? "Hybrid"
                                                                                                                                             : "Tie",
           COLOR_RESET);
    printf("  (%d vs %d)\n", cs->total_context_switches, hs->total_context_switches);

    printf("\n================================================================\n");
}
