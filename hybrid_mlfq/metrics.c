/*
 * metrics.c
 * ---------
 * Computes and displays scheduling performance metrics for Hybrid MLFQ.
 * Output format is identical to Classic MLFQ for direct comparison.
 *
 *   - Per-process: WT, TAT, RT
 *   - Averages:    Avg WT, Avg TAT, Avg RT
 *   - System-wide: Throughput, CPU Utilization
 *   - Queue analysis: usage, time, CPU distribution
 *   - Colour-coded scaled Gantt chart
 */

#include <stdio.h>
#include "metrics.h"

/* ---- ANSI colour codes for queue-level highlighting ---- */
#define COLOR_Q1 "\033[32m" /* Green  — Q1 (RR)   */
#define COLOR_Q2 "\033[33m" /* Yellow — Q2 (SRTF) */
#define COLOR_Q3 "\033[34m" /* Blue   — Q3 (Pri)  */
#define COLOR_Q4 "\033[31m" /* Red    — Q4 (FCFS) */
#define COLOR_RESET "\033[0m"

static const char *qcolor[] = {COLOR_Q1, COLOR_Q2, COLOR_Q3, COLOR_Q4};

void calculateMetrics(Process processes[], int n, int total_time,
                      const SchedulerStats *stats, double exec_secs)
{
    float total_wt = 0.0f;
    float total_tat = 0.0f;
    float total_rt = 0.0f;
    int total_burst = 0;

    for (int i = 0; i < n; i++)
    {
        total_wt += processes[i].waiting_time;
        total_tat += processes[i].turnaround_time;
        total_rt += processes[i].response_time;
        total_burst += processes[i].burst_time;
    }

    /* ---- 1. Per-process results table ---- */
    printf("\n");
    printf("==============================================================\n");
    printf("             Hybrid MLFQ Scheduling Results\n");
    printf("==============================================================\n\n");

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

    /* ---- 2. Averages ---- */
    float avg_wt = total_wt / n;
    float avg_tat = total_tat / n;
    float avg_rt = total_rt / n;

    printf(" Average Waiting Time       = %.2f\n", avg_wt);
    printf(" Average Turnaround Time    = %.2f\n", avg_tat);
    printf(" Average Response Time      = %.2f\n", avg_rt);

    float throughput = 0.0f;
    float cpu_util = 0.0f;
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
    /* 3. SCHEDULER ANALYSIS REPORT                                   */
    /* ============================================================== */
    printf("\n");
    printf("==================================================\n");
    printf("          SCHEDULER ANALYSIS REPORT\n");
    printf("==================================================\n");

    /* ---- Scheduler Overhead Metrics ---- */
    printf("\n--- Scheduler Overhead Metrics ---\n");
    printf(" Total Scheduler Decisions       : %d\n", stats->scheduler_decisions);
    printf(" Total Context Switches          : %d\n", stats->total_context_switches);
    printf(" Total Queue Demotions           : %d\n", stats->queue_switches);
    printf(" Total Comparisons (SRTF+Pri)    : %d\n", stats->comparison_count);

    /* ---- 4. Queue Usage Per Process ---- */
    printf("\n--- Queue Usage Per Process ---\n");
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

    /* ---- Code Complexity Indicators ---- */
    printf("\n--- Code Complexity Indicators ---\n");
    printf(" Total Scheduler Decisions       : %d\n", stats->scheduler_decisions);
    printf(" Total Conditional Checks (est.) : %d\n",
           stats->scheduler_decisions + stats->comparison_count);
    printf(" Total Loops Executed            : %d\n", stats->main_loop_iterations);

    /* ---- CPU Utilization & Busy Time ---- */
    printf("\n--- CPU Utilization ---\n");
    printf(" Total Busy Time                 : %d ticks\n", stats->total_busy_time);
    printf(" Total Simulation Time           : %d ticks\n", total_time);
    if (total_time > 0)
    {
        printf(" CPU Utilization                 : %.2f%%\n",
               ((float)stats->total_busy_time / total_time) * 100.0f);
    }

    /* ---- 5. Time Spent in Each Queue (per process) ---- */
    printQueueTimePerProcess(processes, n);

    /* ---- 6. CPU Time per Queue ---- */
    printQueueCPUDistribution(stats);

    /* ---- 7. Gantt Chart ---- */
    printGanttChart(stats);

    /* ---- 8. Program Execution Time ---- */
    printf("\n--- Program Execution Time ---\n");
    printf(" Wall-clock Time                 : %.6f seconds\n", exec_secs);

    printf("\n==================================================\n");
}

/* ============================================================== */
/* Print time each process spent executing in each queue           */
/* ============================================================== */
void printQueueTimePerProcess(Process processes[], int n)
{
    printf("\n---------- Time Spent in Each Queue ----------\n");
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

/* ============================================================== */
/* Print total CPU ticks consumed by each queue level              */
/* ============================================================== */
void printQueueCPUDistribution(const SchedulerStats *stats)
{
    printf("\n------- CPU Time Used by Each Queue -------\n");
    printf(" Q1 (RR)   CPU Time : %d ticks\n", stats->queue_cpu_time[0]);
    printf(" Q2 (SRTF) CPU Time : %d ticks\n", stats->queue_cpu_time[1]);
    printf(" Q3 (Pri)  CPU Time : %d ticks\n", stats->queue_cpu_time[2]);
    printf(" Q4 (FCFS) CPU Time : %d ticks\n", stats->queue_cpu_time[3]);
    int total_q = 0;
    for (int q = 0; q < NUM_QUEUES; q++)
        total_q += stats->queue_cpu_time[q];
    printf(" Total              : %d ticks\n", total_q);
}

/* ============================================================== */
/* Print a multi-row, fixed-width, colour-coded Gantt chart        */
/* At most MAX_BLOCKS_PER_ROW blocks per line for readability      */
/* ============================================================== */
#define BLOCK_WIDTH 8
#define MAX_BLOCKS_PER_ROW 10

void printGanttChart(const SchedulerStats *stats)
{
    int cnt = stats->gantt.count;
    if (cnt == 0)
    {
        printf("\n(No Gantt data recorded)\n");
        return;
    }

    printf("\n---------------- GANTT CHART ----------------\n\n");

    /* ---- ASCII legend (no special characters) ---- */
    printf(" Legend: ");
    printf("%sQ1(RR q=%d)%s | ", COLOR_Q1, Q1_QUANTUM, COLOR_RESET);
    printf("%sQ2(SRTF)%s | ", COLOR_Q2, COLOR_RESET);
    printf("%sQ3(Priority)%s | ", COLOR_Q3, COLOR_RESET);
    printf("%sQ4(FCFS)%s\n\n", COLOR_Q4, COLOR_RESET);

    /* ---- Print in rows of MAX_BLOCKS_PER_ROW ---- */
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

        /* Process blocks — fixed width */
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
